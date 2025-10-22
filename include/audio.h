#pragma once

#include <string>
#include <vector>

namespace sdr_radio
{
namespace audio
{
void WriteWav(const std::vector<float>& data, double fs,
               const std::string& filename = "wegl.wav");
}

}  // namespace sdr_radio