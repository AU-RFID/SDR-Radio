#include "device.h"

namespace sdr_radio
{
namespace device
{

static constexpr double RATE = 2.06e6;      /* signals per second(fs) */
static constexpr double FREQUENCY = 91.1e6; /* WEGL */
static constexpr double GAIN = 100.0;
static constexpr double BANDWIDTH = 200e3;

uhd::usrp::multi_usrp::sptr get_device(void)
{
  uhd::usrp::multi_usrp::sptr usrp = uhd::usrp::multi_usrp::make("");
  return usrp;
}

void config_device(uhd::usrp::multi_usrp::sptr &usrp)
{
  usrp->set_rx_rate(RATE);
  usrp->set_rx_bandwidth(BANDWIDTH);
  uhd::tune_request_t tune_request(FREQUENCY);
  usrp->set_rx_freq(tune_request);
  usrp->set_rx_gain(GAIN);
}

}  // namespace device
}  // namespace sdr_radio