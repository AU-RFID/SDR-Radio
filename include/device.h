#pragma once

#include <uhd/stream.hpp>
#include <uhd/types/stream_cmd.hpp>
#include <uhd/types/tune_request.hpp>
#include <uhd/usrp/multi_usrp.hpp>
#include <uhd/utils/safe_main.hpp>
#include <uhd/utils/thread_priority.hpp>

namespace sdr_radio
{
namespace device
{

uhd::usrp::multi_usrp::sptr get_device(void);
void config_device(uhd::usrp::multi_usrp::sptr &usrp);

}  // namespace device

}  // namespace sdr_radio