#include "filter.h"

#include <corecrt_math_defines.h>

#include <algorithm>

namespace sdr_radio
{
namespace filter
{

std::vector<float> MakeLpTaps(const double& fs)
{
  const int fir_taps = 21;
  const double fir_cut = 90.0e3;
  std::vector<float> taps(fir_taps);
  double wc = 2.0 * M_PI * fir_cut / fs;
  int mid = fir_taps / 2;
  for (int n = 0; n < fir_taps; ++n)
  {
    int k = n - mid;
    double w = (k == 0) ? 1.0 : std::sin(wc * k) / (M_PI * k);  // sinc
    taps[n] =
        w *
        (0.54 - 0.46 * std::cos(2.0 * M_PI * n / (fir_taps - 1)));  // Hamming
  }
  return taps;
}

std::vector<std::complex<float>> Fir(const std::vector<std::complex<float>>& in,
                                     const std::vector<float>& taps)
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

std::vector<float> FmDemod(const std::vector<std::complex<float>>& in,
                           const double& fs)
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

std::vector<float> Deemph(const std::vector<float>& in, const double& fs)
{
  const float alpha =
      1.0f - std::exp(-2.0f * float(M_PI) * 15.0e3f / float(fs));
  std::vector<float> out(in.size());
  out[0] = in[0] * alpha;

  for (size_t n = 1; n < in.size(); ++n)
    out[n] = alpha * in[n] + (1.0f - alpha) * out[n - 1];
  return out;
}

void Normalize(std::vector<float>& v)
{
  auto max_it = std::max_element(v.begin(), v.end(), [](float a, float b)
                                 { return std::fabs(a) < std::fabs(b); });
  float peak = std::fabs(*max_it);
  if (peak > 0.0f)
    for (float& s : v) s /= peak;
}

}  // namespace filter
}  // namespace sdr_radio