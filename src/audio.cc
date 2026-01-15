#include "audio.h"

#include <cstdint>
#include <fstream>

//This file is mainly for the WriteWav function

namespace sdr_radio
{
namespace audio
{

//Helper function that writes in little-endian order (Wav requires this)
template <typename T>
void write_le(std::ofstream &f, T val)
{
  f.write(reinterpret_cast<const char *>(&val), sizeof(T));
}

//Writes to a Wav file
// @param data: Audio samples normalized to (-1.0, 1.0)
// @param fs: Sample rate in Hz (essentially Samples/second)
// @param filename: The output wav filename
void WriteWav(const std::vector<float> &data, double fs,
              const std::string &filename)
{
  const uint32_t num_samples = data.size();
  const uint32_t byte_rate = static_cast<uint32_t>(fs * 2); //fs * (channels * bytes per sample) = fs * (1*2)
  const uint32_t data_size = num_samples * 2; //Total bytes (2 bytes per sample [each sample is 16 bits])
  const uint32_t riffSize = 36 + data_size; //Size of the entire file
  std::ofstream out(filename, std::ios::binary);
  if (!out) throw std::runtime_error("can't open file");

  /* RIFF header (RIFF is a format)*/
  out.write("RIFF", 4);
  write_le<uint32_t>(out, riffSize);
  out.write("WAVE", 4);

  /* fmt chunk */
  out.write("fmt ", 4);
  write_le<uint32_t>(out, 16);  // sub-chunk size
  write_le<uint16_t>(out, 1);   // PCM
  write_le<uint16_t>(out, 1);   // mono
  write_le<uint32_t>(out, static_cast<uint32_t>(fs));
  write_le<uint32_t>(out, byte_rate);
  write_le<uint16_t>(out, 2);   // block align
  write_le<uint16_t>(out, 16);  // bits per sample

  /* data chunk */
  out.write("data", 4); //Sub-chunk ID
  write_le<uint32_t>(out, data_size); //Sub-chunk size

  /* convert float [-1,1] to int16 and write */
  for (float s : data)
  {
    int16_t v = static_cast<int16_t>(s * 32767.0f);
    write_le<int16_t>(out, v);
  }
}

}  // namespace audio

}  // namespace sdr_radio
