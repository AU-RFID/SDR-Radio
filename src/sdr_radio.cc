#include <corecrt_math_defines.h>

#include <algorithm>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "audio.h"
#include "device.h"


static constexpr int FIR_TAPS = 21;
static constexpr double FIR_CUT = 90.0e3;
std::vector<float> make_lp_taps(double fs)
{
  std::vector<float> taps(FIR_TAPS);
  double wc = 2.0 * M_PI * FIR_CUT / fs;
  int mid = FIR_TAPS / 2;
  for (int n = 0; n < FIR_TAPS; ++n)
  {
    int k = n - mid;
    double w = (k == 0) ? 1.0 : std::sin(wc * k) / (M_PI * k);  // sinc
    taps[n] =
        w *
        (0.54 - 0.46 * std::cos(2.0 * M_PI * n / (FIR_TAPS - 1)));  // Hamming
  }
  return taps;
}

/*
 * Simple FIR helper: 1-D convolution (only the valid part)
 */
std::vector<std::complex<float>> Fir(const std::vector<std::complex<float>> &in,
                                     const std::vector<float> &taps)
{
  const int M = taps.size();
  std::vector<std::complex<float>> out(in.size() - M + 1);
  for (size_t n = 0; n < out.size(); ++n)
  {
    std::complex<float> sum(0, 0);
    for (int k = 0; k < M; ++k) sum += in[n + k] * taps[k];
    out[n] = sum;
  }
  return out;
}

std::vector<float> FmDemod(const std::vector<std::complex<float>> &in,
                           double fs)
{
  const float scale = fs / (2.0f * float(M_PI) * 75.0e3f);
  std::vector<float> out(in.size() - 1);

  for (size_t n = 1; n < in.size(); ++n)
  {
    std::complex<float> diff = in[n] * std::conj(in[n - 1]);
    float angle = std::atan2(diff.imag(), diff.real());
    out[n - 1] = angle * scale;
  }
  return out;
}

std::vector<float> Deemph(const std::vector<float> &in, double fs)
{
  const float alpha =
      1.0f - std::exp(-2.0f * float(M_PI) * 15.0e3f / float(fs));
  std::vector<float> out(in.size());
  out[0] = in[0] * alpha;

  for (size_t n = 1; n < in.size(); ++n)
    out[n] = alpha * in[n] + (1.0f - alpha) * out[n - 1];
  return out;
}

void Normalize(std::vector<float> &v)
{
  auto max_it = std::max_element(v.begin(), v.end(), [](float a, float b)
                                 { return std::fabs(a) < std::fabs(b); });
  float peak = std::fabs(*max_it);
  if (peak > 0.0f)
    for (float &s : v) s /= peak;
}

int UHD_SAFE_MAIN(int argc, char **argv)
{
  uhd::usrp::multi_usrp::sptr usrp = sdr_radio::device::get_device();
  sdr_radio::device::config_device(usrp);
  uhd::stream_args_t stream_args("fc32");
  uhd::rx_streamer::sptr stream = usrp->get_rx_stream(stream_args);
  uhd::stream_cmd_t stream_cmd(uhd::stream_cmd_t::STREAM_MODE_START_CONTINUOUS);
  stream_cmd.stream_now = true;
  usrp->issue_stream_cmd(stream_cmd);
  size_t buffer_size = 30e6;
  auto sample_buffer = std::vector<std::complex<float>>(buffer_size);
  uhd::rx_metadata_t metadata;
  size_t samples_received = 0;
  size_t samples_to_recv = 7000;
  while (samples_received < buffer_size)
  {
    if (samples_to_recv + samples_received > buffer_size)
    {
      samples_to_recv = buffer_size - samples_received;
    }
    samples_received += stream->recv(&sample_buffer[samples_received],
                                     samples_to_recv, metadata, 5.0);
  }

  auto taps = make_lp_taps(usrp->get_rx_rate());
  auto ch_filt = Fir(sample_buffer, taps);
  auto audio_raw = FmDemod(ch_filt, usrp->get_rx_rate());
  auto audio_filt = Deemph(audio_raw, usrp->get_rx_rate());
  Normalize(audio_filt);
  sdr_radio::audio::WriteWav(audio_filt, usrp->get_rx_rate());
  std::cout << "WAV written: wegl.wav\n";
  return EXIT_SUCCESS;
}
