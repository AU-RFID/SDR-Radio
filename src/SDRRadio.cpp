#include <uhd/utils/thread_priority.hpp>
#include <uhd/utils/safe_main.hpp>
#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/types/tune_request.hpp>
#include <iostream>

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
	std::cout << usrp->get_pp_string() << std::endl;
	return usrp;
}