#include <corecrt_math_defines.h>

#include <complex>
#include <uhd/stream.hpp>
#include <uhd/types/stream_cmd.hpp>
#include <uhd/utils/safe_main.hpp>
#include <vector>

#include "audio.h"
#include "device.h"
#include "filter.h"

/**
 * This is the main entry point for the SDR FM radio receiver
 * This program:
 * 1. Connects to a USRP B210 device and configures it for FM reception
 * 2. Streams ~15 seconds of raw IQ samples from 91.1 MHz (WEGL radio station)
 * 3. Applies digital signal processing to demodulate the FM signal
 * 4. Writes the recovered audio to a WAV file
 * 
 * UHD_SAFE_MAIN is a wrapper that provides proper error handling and cleanup
 */
int UHD_SAFE_MAIN(int argc, char **argv)
{
  // DEVICE INITIALIZATION
  // Create a connection to the usrp device (auto-detects first available one)
  uhd::usrp::multi_usrp::sptr usrp = sdr_radio::device::GetDevice();

  // Configure the USRP for FM radio reception
  // Sample rate, freq, gain, bandwidth set in device.cc 
  sdr_radio::device::ConfigDevice(usrp);

  // STREAM SETUP
  uhd::stream_args_t stream_args("fc32"); //Create stream arguments specifying complex float32 samples (I/Q pairs)
  uhd::rx_streamer::sptr stream = usrp->get_rx_stream(stream_args); //Get a receiver streamer object to read samples from the USRP
  uhd::stream_cmd_t stream_cmd(uhd::stream_cmd_t::STREAM_MODE_START_CONTINUOUS); //Create a stream command for continuous streaming mode
  // Start streaming immediately
  stream_cmd.stream_now = true;
  // Issue the command to start the data stream from the USRP
  usrp->issue_stream_cmd(stream_cmd);

  // DATA ACQUISITION
  // Allocate buffer for 30 million samples (At 2.06 MHz sample rate, this is about 14.56 seconds of data)
  size_t buffer_size = 30e6;
  auto sample_buffer = std::vector<std::complex<float>>(buffer_size); // Create a vector to hold complex samples (I/Q data from the radio)
  uhd::rx_metadata_t metadata; // Metadata object to receive info about the stream (timestamps, errors, etc.)
  size_t samples_received = 0; // Counter to track how many samples we've received so far
  size_t samples_to_recv = 7000; // Number of samples to request in each recv() call. Smaller chunks allow more frequent progress updates and prevent buffer overflows
  while (samples_received < buffer_size) // Loop until we've filled the entire buffer
  {
    // Check if requesting the full chunk would exceed the buffer - on the last iteration, only request enough samples to fill the buffer exactly
    if (samples_to_recv + samples_received > buffer_size)
    {
      samples_to_recv = buffer_size - samples_received;
    }

    // Receive samples from the USRP into our buffer
    // - &sample_buffer[samples_received]: pointer to where new samples should be stored
    // - samples_to_recv: maximum number of samples to receive
    // - metadata: receives stream metadata
    // - 5.0: timeout in seconds
    // Returns: actual number of samples received
    samples_received += stream->recv(&sample_buffer[samples_received],
                                     samples_to_recv, metadata, 5.0);
  }

  // SIGNAL PROCESSING CHAIN
  // Step 1: Generate low-pass filter coefficients (taps)
  // This creates a 90 kHz low-pass filter to remove (aka filter out) out-of-band noise and select only the FM channel we're interested in
  auto taps = sdr_radio::filter::MakeLpTaps(usrp->get_rx_rate());

  // Step 2: Apply the FIR low-pass filter to the rwa IQ samples
  // This removes high-frequency noise and adjacent channels. Input: 30M complex samples / Output: slightly fewer due to filter edge effects
  auto ch_filt = sdr_radio::filter::Fir(sample_buffer, taps);

  // Step 3: Demodulate the FM signal to extract audio
  // Uses polar discriminator method to detect frequency changes. Input: filtered complex samples / Output: real-valued audio samples
  auto audio_raw = sdr_radio::filter::FmDemod(ch_filt, usrp->get_rx_rate());

  // Step 4: Apply de-emphasis filter
  // FM broadcaster pre-emphasize high frequencies- we de-emphasize to restore flat response
  // This is a 15 kHz low-pass that compensates forr the transmitter's pre-emphasis
  auto audio_filt = sdr_radio::filter::Deemph(audio_raw, usrp->get_rx_rate());

  // Step 5: Normalize the audio to prevent clipping
  // Scales the signal so the loudest sample is at maximum amplitude (1.0). This ensures we use the full dynamic range without distortion.
  sdr_radio::filter::Normalize(audio_filt);

  // OUTPUT
  // Write the processed audio to a WAV file
  // The file will contain approximately 15 seconds of demodulated FM radio audio
  sdr_radio::audio::WriteWav(audio_filt, usrp->get_rx_rate());

  // Return success status
  return EXIT_SUCCESS;
}
