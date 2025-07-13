#include <uhd/utils/thread_priority.hpp>
#include <uhd/utils/safe_main.hpp>
#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/types/tune_request.hpp>
#include <uhd/types/stream_cmd.hpp>
#include <uhd/stream.hpp>

#include <iostream>
#include <cstddef>
#include <vector>
#include <complex>
#include <thread>
#include <chrono>

#define RATE 2.06e6 /* signals per second */
#define FREQUENCY 91.1e6 /* WEGL */
#define GAIN 40.0         
#define BANDWIDTH 2.0e6 /* bandwidth in Hz (which is in terms of signals per seconds) */

uhd::usrp::multi_usrp::sptr get_device(void);
void config_device(uhd::usrp::multi_usrp::sptr &usrp);

int main()
{
	uhd::usrp::multi_usrp::sptr usrp = get_device();
    config_device(usrp);

    std::cout << "RX Rate:   " << usrp->get_rx_rate()/1e6   << " Msps\n";
    std::cout << "RX Freq:   " << usrp->get_rx_freq()/1e6   << " MHz\n";
    std::cout << "RX Gain:   " << usrp->get_rx_gain()       << " dB\n";
	std::this_thread::sleep_for(std::chrono::seconds(5));
	uhd::stream_args_t stream_args("fc32");
	uhd::rx_streamer::sptr stream = usrp->get_rx_stream(stream_args);

	uhd::stream_cmd_t stream_cmd(uhd::stream_cmd_t::STREAM_MODE_START_CONTINUOUS);
	stream_cmd.stream_now = true;
	usrp->issue_stream_cmd(stream_cmd);

	size_t samples = 1e6;
	std::vector<std::complex<float>> sample_buffer(samples);

	std::cout << "calling uhd recv" << std::endl;
	uhd::rx_metadata_t metadata;
	size_t samples_received = stream->recv(&sample_buffer.front(), sample_buffer.size(), metadata, 20.0);
	std::cout << "Received " << samples_received << " samples.\n";
	for(auto sample: sample_buffer)
	{
		std::cout << sample.real() << "," << sample.imag() << std::endl;
	}
	return 0;
}

void config_device(uhd::usrp::multi_usrp::sptr &usrp)
{
    usrp->set_rx_rate(RATE);
    usrp->set_rx_bandwidth(BANDWIDTH);

    uhd::tune_request_t tune_request(FREQUENCY);
    usrp->set_rx_freq(tune_request);
    usrp->set_rx_gain(GAIN);
}

uhd::usrp::multi_usrp::sptr get_device(void)
{
	uhd::usrp::multi_usrp::sptr usrp = uhd::usrp::multi_usrp::make("");
	// std::cout << usrp->get_pp_string() << std::endl;
	return usrp;
}