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
#include <algorithm>
#include <corecrt_math_defines.h>
#include <fstream>

#define RATE 2.06e6 /* signals per second */
#define FREQUENCY 91.1e6 /* WEGL */
#define GAIN 40.0         
#define BANDWIDTH 2.0e6 /* bandwidth in Hz (which is in terms of signals per seconds) */

uhd::usrp::multi_usrp::sptr get_device(void);
void config_device(uhd::usrp::multi_usrp::sptr &usrp);

/*
 * Low pass with 21 taps and 100khz cut-off
 */
static constexpr int    FIR_TAPS = 21;
static constexpr double FIR_CUT  = 100.0e3;          // 100 kHz one-sided
std::vector<float> make_lp_taps(double fs)
{
    std::vector<float> taps(FIR_TAPS);
    double   wc   = 2.0 * M_PI * FIR_CUT / fs;
    int      mid  = FIR_TAPS / 2;
    for (int n = 0; n < FIR_TAPS; ++n)
    {
        int    k = n - mid;
        double w = (k == 0) ? 1.0 : std::sin(wc * k) / (M_PI * k);      // sinc
        taps[n]  = w * (0.54 - 0.46 * std::cos(2.0 * M_PI * n / (FIR_TAPS - 1))); // Hamming
    }
    return taps;
}

/*
 * Simple FIR helper: 1-D convolution (only the valid part)
 */
std::vector<std::complex<float>>
fir(const std::vector<std::complex<float>>& in,
    const std::vector<float>&              taps)
{
    const int M   = taps.size();
    const int mid = M / 2;
    std::vector<std::complex<float>> out(in.size() - M + 1);

    for (size_t n = 0; n < out.size(); ++n)
    {
        std::complex<float> sum(0, 0);
        for (int k = 0; k < M; ++k)
            sum += in[n + k] * taps[k];
        out[n] = sum;
    }
    return out;
}

std::vector<float>
fm_demod(const std::vector<std::complex<float>>& in, double fs)
{
    const float scale = fs / (2.0f * float(M_PI) * 75.0e3f);
    std::vector<float> out(in.size() - 1);

    for (size_t n = 1; n < in.size(); ++n)
    {
        std::complex<float> diff = in[n] * std::conj(in[n - 1]);
        float angle = std::atan2(diff.imag(), diff.real());
        out[n - 1]  = angle * scale;
    }
    return out;
}

std::vector<float>
deemph(const std::vector<float>& in, double fs)
{
    const float alpha = 1.0f - std::exp(-2.0f * float(M_PI) * 15.0e3f / float(fs));
    std::vector<float> out(in.size());
    out[0] = in[0] * alpha;

    for (size_t n = 1; n < in.size(); ++n)
        out[n] = alpha * in[n] + (1.0f - alpha) * out[n - 1];
    return out;
}

void normalize(std::vector<float>& v)
{
    auto max_it = std::max_element(v.begin(), v.end(),
                                   [](float a, float b){ return std::fabs(a) < std::fabs(b); });
    float peak = std::fabs(*max_it);
    if (peak > 0.0f)
        for (float& s : v) s /= peak;
}

/* --- helper: write little-endian 16-bit/32-bit words --- */
template<typename T>
void write_le(std::ofstream& f, T val)
{
    f.write(reinterpret_cast<const char*>(&val), sizeof(T));
}

/* --- write a minimal mono 16-bit PCM WAVE file --- */
void write_wav(const std::vector<float>& samples,
               double fs,
               const std::string& filename = "wegl.wav")
{
    const uint32_t nSamples = samples.size();
    const uint32_t byteRate = static_cast<uint32_t>(fs * 2); // 2 bytes/sample
    const uint32_t dataSize = nSamples * 2;
    const uint32_t riffSize = 36 + dataSize;

    std::ofstream out(filename, std::ios::binary);
    if(!out) throw std::runtime_error("can't open file");

    /* RIFF header */
    out.write("RIFF", 4);
    write_le<uint32_t>(out, riffSize);
    out.write("WAVE", 4);

    /* fmt chunk */
    out.write("fmt ", 4);
    write_le<uint32_t>(out, 16);          // sub-chunk size
    write_le<uint16_t>(out, 1);           // PCM
    write_le<uint16_t>(out, 1);           // mono
    write_le<uint32_t>(out, static_cast<uint32_t>(fs));
    write_le<uint32_t>(out, byteRate);
    write_le<uint16_t>(out, 2);           // block align
    write_le<uint16_t>(out, 16);          // bits per sample

    /* data chunk */
    out.write("data", 4);
    write_le<uint32_t>(out, dataSize);

    /* convert float [-1,1] to int16 and write */
    for(float s : samples)
    {
        int16_t v = static_cast<int16_t>(s * 32767.0f);
        write_le<int16_t>(out, v);
    }
}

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

	size_t samples = 10e6;
	std::vector<std::complex<float>> sample_buffer(samples);

	std::cout << "calling uhd recv" << std::endl;
	uhd::rx_metadata_t metadata;
	size_t samples_received = stream->recv(&sample_buffer.front(), sample_buffer.size(), metadata, 20.0);
	std::cout << "Received " << samples_received << " samples.\n";
	/* ----------  Processing pipeline  ---------- */
    // 1) Channel-selection filter
    auto taps       = make_lp_taps(RATE);
    auto ch_filt    = fir(sample_buffer, taps);

    // 2) FM demod
    auto audio_raw  = fm_demod(ch_filt, RATE);

    // 3) Audio low-pass / de-emphasis
    auto audio_filt = deemph(audio_raw, RATE);

    // 4) Normalize
    normalize(audio_filt);
	write_wav(audio_filt, RATE);   // saves wegl.wav in the working directory
	std::cout << "WAV written: wegl.wav\n";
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