#include <corecrt_math_defines.h>

#include <complex>
#include <uhd/stream.hpp>
#include <uhd/types/stream_cmd.hpp>
#include <uhd/utils/safe_main.hpp>
#include <vector>

#include "audio.h"
#include "device.h"
#include "filter.h"

int UHD_SAFE_MAIN(int argc, char **argv)
{
  uhd::usrp::multi_usrp::sptr usrp = sdr_radio::device::GetDevice();
  sdr_radio::device::ConfigDevice(usrp);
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

  auto taps = sdr_radio::filter::MakeLpTaps(usrp->get_rx_rate());
  auto ch_filt = sdr_radio::filter::Fir(sample_buffer, taps);
  auto audio_raw = sdr_radio::filter::FmDemod(ch_filt, usrp->get_rx_rate());
  auto audio_filt = sdr_radio::filter::Deemph(audio_raw, usrp->get_rx_rate());
  sdr_radio::filter::Normalize(audio_filt);
  sdr_radio::audio::WriteWav(audio_filt, usrp->get_rx_rate());
  return EXIT_SUCCESS;
}
