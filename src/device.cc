#include "device.h"

#include <uhd/types/tune_request.hpp>

namespace sdr_radio
{
namespace device
{

//Rate: rate at which the USRP will digitize the incoming signal
//Center frequency: frequency to tune to
//Receiver gain: amplification of the received signal (Higher = stronger signal but more noise. Lower = weaker signal but less noise)
static constexpr double RATE = 2.06e6;      /* signals per second(fs) */
static constexpr double FREQUENCY = 91.1e6; /* WEGL */
static constexpr double GAIN = 100.0;
static constexpr double BANDWIDTH = 200e3;

/**
 * GetDevice creates a connection ot the first available USRP device on the system.
 * The empty string parameter tells UHD to auto-detect the device.
 * @return uhd::usrp::multi_usrp::sptr - a shared pointer to the USRP device object.
 */
uhd::usrp::multi_usrp::sptr GetDevice(void)
{
  //creates the USRP device using auto-detection
  uhd::usrp::multi_usrp::sptr usrp = uhd::usrp::multi_usrp::make("");
  return usrp;
}

/**
 * ConfigDevice stes up all necessary receiver parameters like sample rate, bandwidth, center frequency,
 * and gain to prepare the device for capturing FM radio signals.
 * @param usrp - reference to the USRP device shared pointer to configure
 */
void ConfigDevice(uhd::usrp::multi_usrp::sptr &usrp)
{
  //how many times per second we sample the signal. Set before tuning to ensure proper filtering and decimation
  usrp->set_rx_rate(RATE);

  //set tye RF front-end bandwidth- filters out signals outside this range. Helps reduce nosie and interference from adjacent channels
  usrp->set_rx_bandwidth(BANDWIDTH);

  //Create a tune request for the desired frequency (will tell the USRP which freq to center on for reception)
  uhd::tune_request_t tune_request(FREQUENCY);

  //Apply the tune request (shifts the local oscillator to 91.1 MHz)
  //This centers our 200kHz bandwidth window around hte WEGL station
  usrp->set_rx_freq(tune_request);

  //Set the receiver gain - amplifies weak RF signal from the antenna. 
  //Gain of 100 dB provides strong amplification suitable for FM broadcast reception
  usrp->set_rx_gain(GAIN);
}

}  // namespace device
}  // namespace sdr_radio