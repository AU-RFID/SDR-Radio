#pragma once

#include <complex>
#include <vector>

namespace sdr_radio
{
namespace filter
{

/**
 * @brief 
 * 
 * @param fs 
 * @return std::vector<float> 
 */
std::vector<float> MakeLpTaps(const double& fs);

/**
 * @brief Simple FIR filter. 1-D convolution (only the valid part).
 * 
 * @param in 
 * @param taps 
 * @return std::vector<std::complex<float>> 
 */
std::vector<std::complex<float>> Fir(const std::vector<std::complex<float>>& in,
                                     const std::vector<float>& taps);

/**
 * @brief 
 * 
 * @param in 
 * @param fs 
 * @return std::vector<float> 
 */
std::vector<float> FmDemod(const std::vector<std::complex<float>>& in,
                           const double& fs);

/**
 * @brief 
 * 
 * @param in 
 * @param fs 
 * @return std::vector<float> 
 */
std::vector<float> Deemph(const std::vector<float>& in, const double& fs);

/**
 * @brief 
 * 
 * @param v 
 */
void Normalize(std::vector<float>& v);

}  // namespace filter
}  // namespace sdr_radio