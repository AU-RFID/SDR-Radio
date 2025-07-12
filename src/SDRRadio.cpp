#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/stream.hpp>
#include <iostream>
#include <string>
#include <memory>
#include <chrono>

int main()
{
	// Initialize device
	uhd::usrp::multi_usrp::sptr sdr = uhd::usrp::multi_usrp::make("");
	std::cout << sdr->get_pp_string() << std::endl;
	return 0;
}