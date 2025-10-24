#pragma once


#include <uhd/usrp/multi_usrp.hpp>

namespace sdr_radio
{
namespace device
{

/**
 * @brief Get the Device object
 * 
 * @return uhd::usrp::multi_usrp::sptr 
 */
uhd::usrp::multi_usrp::sptr GetDevice(void);

/**
 * @brief 
 * 
 * @param usrp 
 */
void ConfigDevice(uhd::usrp::multi_usrp::sptr &usrp);

}  // namespace device

}  // namespace sdr_radio