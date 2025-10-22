#pragma once


#include <uhd/usrp/multi_usrp.hpp>

namespace sdr_radio
{
namespace device
{

uhd::usrp::multi_usrp::sptr GetDevice(void);
void ConfigDevice(uhd::usrp::multi_usrp::sptr &usrp);

}  // namespace device

}  // namespace sdr_radio