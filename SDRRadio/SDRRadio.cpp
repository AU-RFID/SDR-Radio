#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/stream.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <chrono>
// using namespace std;
// using namespace uhd;
// using this_thread::sleep_for;

// Test device existence in the command prompt: "uhd_usrp_probe"

int main()
{
	// Initialize device
	// usrp::multi_usrp::sptr sdr = usrp::multi_usrp::make("");
	// cout << sdr->get_pp_string() << endl;

	// // Set sample rate
	// double rxRate = 1e6; // 10^6 (1,000,000) IQ samples a second
	// sdr->set_rx_rate(rxRate);

	// // Set frequency
	// double frequency = 91.1e6; // 91.1 MHz (WEGL)
	// sdr->set_rx_freq(frequency);

	// // Set active antenna
	// sdr->set_rx_antenna("RX2");
	// sdr->set_rx_bandwidth(rxRate);

	// // Wait for settings to apply (possibly not necessary...)
	// sleep_for(chrono::seconds(1));

	// // Request a data stream of 32-bit complex floats
	// stream_args_t streamArguments("fc32");
	// rx_streamer::sptr rxStream = sdr->get_rx_stream(streamArguments);

	// // Tell the stream to start
	// stream_cmd_t streamCommand(stream_cmd_t::STREAM_MODE_START_CONTINUOUS);
	// streamCommand.stream_now = true;
	// sdr->issue_stream_cmd(streamCommand);

	// // Set up sample buffer
	// size_t samples = rxRate; // 1 second worth of samples
	// vector<complex<float>> sampleBuffer(samples);

	// // Receive the samples
	// rx_metadata_t metadata;
	// size_t samplesReceived = rxStream->recv(&sampleBuffer.front(), sampleBuffer.size(), metadata, 3.0);
	// cout << "Received " << samplesReceived << " samples.\n";

	return 0;
}