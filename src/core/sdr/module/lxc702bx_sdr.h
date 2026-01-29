/**
 * @file lxc702bx_sdr.h
 * @author Chen Peng
 * @brief Radio frequency control and intermediate frequency (IF) sampling (wrapped in FPGA) customized for C702BX of Lixing.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_SDR_MODULE_LXC702BX_SDR_H__
#define CORE_SDR_MODULE_LXC702BX_SDR_H__

#include "core/sdr/sdr.h"

namespace core {
    class LXC702BXSDR : public SDR {
      public:
        LXC702BXSDR(std::unique_ptr<SDRStrategy> sdr_strategy, uint32_t device_index, uint32_t ddc_channel_index);
        virtual ~LXC702BXSDR();

      protected:
        virtual uint32_t get_rf_input_count() const override;
        virtual bool share_rf_local_oscillator() const override;

      protected:
        virtual bool set_rf_frequency(uint64_t frequency) override;
        virtual bool set_rf_frequencies(const uint64_t *frequencies, const int32_t *antenna_codes, uint32_t count) override;
        virtual bool set_rf_if_attenuation(int32_t attenuation) override;
        virtual bool set_rf_mode(RadioFrequencyMode value) override;
        virtual bool set_rf_bandwidth(uint64_t value) override;
        virtual bool set_rf(uint64_t frequency, int32_t attenuation, RadioFrequencyMode mode, uint64_t bandwidth) override;
        virtual bool get_rf(uint64_t &frequency, int32_t &attenuation, RadioFrequencyMode &mode, uint64_t &bandwidth) override;
        virtual bool get_rf_temperature(float &value) override;
        virtual bool set_if_ddc(int64_t frequency, uint64_t bandwidth) override;
        virtual bool set_if_bandwidth(uint64_t value) override;
    };
}

#endif