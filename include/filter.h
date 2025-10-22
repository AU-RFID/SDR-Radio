#pragma once

#include <complex>
#include <vector>

namespace sdr_radio
{
namespace filter
{

std::vector<float> MakeLpTaps(const double& fs);

/*
 * Simple FIR filter. 1-D convolution (only the valid part).
 */
std::vector<std::complex<float>> Fir(const std::vector<std::complex<float>>& in,
                                     const std::vector<float>& taps);

std::vector<float> FmDemod(const std::vector<std::complex<float>>& in,
                           const double& fs);

std::vector<float> Deemph(const std::vector<float>& in, const double& fs);

void Normalize(std::vector<float>& v);

}  // namespace filter
}  // namespace sdr_radio