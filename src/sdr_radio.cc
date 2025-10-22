#include <corecrt_math_defines.h>

#include <algorithm>
#include <complex>
#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <uhd/stream.hpp>
#include <uhd/types/stream_cmd.hpp>
#include <uhd/types/tune_request.hpp>
#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/utils/safe_main.hpp>
#include <uhd/utils/thread_priority.hpp>
#include <vector>

#include "audio.h"

static constexpr double RATE = 2.06e6;      /* signals per second */
static constexpr double FREQUENCY = 91.1e6; /* WEGL */
static constexpr double GAIN = 100.0;
static constexpr double BANDWIDTH =
    200e3; /* bandwidth in Hz (which is in terms of signals per seconds) */
static constexpr int FIR_TAPS = 21;
static constexpr double FIR_CUT = 90.0e3;
static std::vector<std::complex<float>> sample_buffer;
uhd::usrp::multi_usrp::sptr get_device(void)
{
  uhd::usrp::multi_usrp::sptr usrp = uhd::usrp::multi_usrp::make("");
  return usrp;
}

void config_device(uhd::usrp::multi_usrp::sptr &usrp)
{
  usrp->set_rx_rate(RATE);
  usrp->set_rx_bandwidth(BANDWIDTH);
  uhd::tune_request_t tune_request(FREQUENCY);
  usrp->set_rx_freq(tune_request);
  usrp->set_rx_gain(GAIN);
}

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
  uhd::usrp::multi_usrp::sptr usrp = get_device();
  config_device(usrp);
  uhd::stream_args_t stream_args("fc32");
  uhd::rx_streamer::sptr stream = usrp->get_rx_stream(stream_args);
  uhd::stream_cmd_t stream_cmd(uhd::stream_cmd_t::STREAM_MODE_START_CONTINUOUS);
  stream_cmd.stream_now = true;
  usrp->issue_stream_cmd(stream_cmd);
  size_t sample_size = 30e6;
  sample_buffer = std::vector<std::complex<float>>(sample_size);
  uhd::rx_metadata_t metadata;
  size_t samples_received = 0;
  size_t samples_to_recv = 7000;
  while (samples_received < sample_size)
  {
    if (samples_to_recv + samples_received > sample_size)
    {
      samples_to_recv = sample_size - samples_received;
    }
    samples_received += stream->recv(&sample_buffer[samples_received],
                                     samples_to_recv, metadata, 5.0);
  }
  std::cout << metadata.strerror() << std::endl;
  auto taps = make_lp_taps(RATE);
  auto ch_filt = Fir(sample_buffer, taps);
  auto audio_raw = FmDemod(ch_filt, RATE);
  auto audio_filt = Deemph(audio_raw, RATE);
  Normalize(audio_filt);
  sdr_radio::audio::WriteWav(audio_filt, RATE);
  std::cout << "WAV written: wegl.wav\n";
  return EXIT_SUCCESS;
}
