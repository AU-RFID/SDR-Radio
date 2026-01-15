#include "filter.h"

#include <corecrt_math_defines.h>

#include <algorithm>

namespace sdr_radio
{
namespace filter
{

  /**
   * MakeLPTaps generates FIR (Finite Impulse Response) filter coefficients for a low-pass filter
   * that allows frequencies below 90 kHz to pass through while attenuating higher frequencies.
   * Uses a Hamming window to reduce ripple in the frequency response.
   * 
   * @param fs: Sample rate in Hz (samples per second)
   * @return std::vector<float> - Vector of filter tap coefficients
   */
std::vector<float> MakeLpTaps(const double& fs)
{
  //Number of filter taps (coefficients) - more taps = sharper cutooff but more computation
  const int fir_taps = 21;
  const double fir_cut = 90.0e3; // Cutoff frequency of 90 kHz
  std::vector<float> taps(fir_taps); // Allocate vector space for the filter coefficients
  double wc = 2.0 * M_PI * fir_cut / fs; // Normalized cutoff frequency (radians/sample)
  int mid = fir_taps / 2;               // Middle index of the filter taps
  for (int n = 0; n < fir_taps; ++n) //Generate each filter tap
  {
    int k = n - mid; //Distance from center tap
    double w = (k == 0) ? 1.0 : std::sin(wc * k) / (M_PI * k);  // sinc
    taps[n] =
        w *
        (0.54 - 0.46 * std::cos(2.0 * M_PI * n / (fir_taps - 1)));  // Hamming
  }
  return taps;
}


/** 
 * Fir performs convolution of the input signal with the filter taps.
 * Each output sample is a weighted sum of M input samples, where M is the number of taps.
 * This filters the signal in the time domain.
 * 
 * @param in - Input signal as complex sample (I/Q data from the radio)
 * @param taps - FIR filter coefficients (from MakeLpTaps)
 * @return std::vector<std::complex<float>> - Filtered output signal
 */
std::vector<std::complex<float>> Fir(const std::vector<std::complex<float>>& in,
                                     const std::vector<float>& taps)
{
  const int M = taps.size(); // M = number of filter taps
  std::vector<std::complex<float>> out(in.size() - M + 1); // Output is shorter than than input by (M-1) samples due to convolution edge effects
  for (size_t n = 0; n < out.size(); ++n) //For each output sample
  {
    std::complex<float> sum(0, 0); //Accumulator for the weighted sum

    // Compute covolution: multiply each tap by corresponding input sample and sum
    // This is the dot product of the filter taps with a window of input samples
    for (int k = 0; k < M; ++k) sum += in[n + k] * taps[k];
    out[n] = sum; // Store the filtered output sample
  }
  return out;
}

/**
 * FmDemod extracts audio from FM-modulated signal by detecting instantaneous frequency changes.
 * FM encodes audio as  frequency variations - this function recovers those variations
 * by measuring the phase difference between consecutive samples
 * 
 * @param in - FM-modulated complex signal (filtered I/Q samples)
 * @param fs - Sample rate in Hz
 * @return std::vector<float> - Demodulated audio signal
 */
std::vector<float> FmDemod(const std::vector<std::complex<float>>& in,
                           const double& fs)
{
  // Scale factor to convert phase diffs to audio amplitude
  // This normalizes the output to proper audio levels
  const float scale = fs / (2.0f * float(M_PI) * 75.0e3f);
  std::vector<float> out(in.size() - 1); // Output has one fewer sample (we need pairs of samples to compute diffs)

  // Process each sample starting from the second one
  for (size_t n = 1; n < in.size(); ++n)
  {
    // Multiply current sample by complex conjugate of prev sample. This computes the phase diff btwn consecutive samples
    std::complex<float> diff = in[n] * std::conj(in[n - 1]);
    float angle = std::atan2(diff.imag(), diff.real()); // Extract the angle (phase) of the result using atan2. This angle represents the instantaneous freq deviation.
    out[n - 1] = angle * scale; // Scale the angle to produce the audio sample. Larger phase diff = higher freq = louder audio
  }
  return out;
}

/**
 * Note: FM  broadcast uses pre-emphasis at the transmitter (boosting high frequencies) to improve signal-to-noise ratio.
 * 
 * Deemph applies de-emphasis (a low-pass filter) at the receiver to restore flat frequency response.
 * Uses a simple one-pole IIR filter with 15 kHz time constant (75 micro-s in North America).
 * 
 * @param in Demodulated FM audio signal
 * @param fs Sample rate in Hz
 * @return std::vector<float> - De-emphasized audio signal
 */
std::vector<float> Deemph(const std::vector<float>& in, const double& fs)
{
  // Calculate filter coefficient for 15 kHz corner freq
  // alpha controls how much new input vs. previous output affect current output, creating a simple decay filter
  const float alpha =
      1.0f - std::exp(-2.0f * float(M_PI) * 15.0e3f / float(fs)); 
  std::vector<float> out(in.size());
  out[0] = in[0] * alpha; // Allocate output buffer

  // Apply one-pole IIR (Infinite Impulse Response) low-pass filter
  // This is a recursive filter: output depends on both current input and previous output
  // This gradually attenuates high frequencies as required by FM de-emphasis
  for (size_t n = 1; n < in.size(); ++n)
    out[n] = alpha * in[n] + (1.0f - alpha) * out[n - 1];
  return out;
}

/**
 * Normalize scales the entire signal so that the loudest sample has amplitude 1.0/
 * This ensures teh audio uses the full dynamic range of the output format without
 * exceeding it (which would cause distortion/clipping).
 * 
 * @param v - Audio signal vector (modified in-place)
 */
void Normalize(std::vector<float>& v)
{
  // Find the sample with the largest absolute value (the peak). Lambda function compares abs values to find a max magnitude.
  auto max_it = std::max_element(v.begin(), v.end(), [](float a, float b)
                                 { return std::fabs(a) < std::fabs(b); });
  float peak = std::fabs(*max_it); //Get the peak amplitude

  // Scale all samples by dividing by the peak. After this, the loudest sample will be exactly 1.0 or -1.0
  if (peak > 0.0f) //Prevents divide-by-zero if signal is silent
    for (float& s : v) s /= peak;
}

}  // namespace filter
}  // namespace sdr_radio