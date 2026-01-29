/**
 * @file tsrl608a1_sdr.h
 * @author Chen Peng
 * @brief Radio frequency control and intermediate frequency (IF) sampling (wrapped in FPGA) customized for RL608A1 of Tanshen.
 * @version 0.1
 * @date 2023-04-27
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */
#ifndef CORE_SDR_MODULE_TSRL608A1_SDR_H
#define CORE_SDR_MODULE_TSRL608A1_SDR_H

#include "core/sdr/sdr.h"

namespace core {
    class TSRL608A1SDR : public SDR {
      public:
        TSRL608A1SDR(std::unique_ptr<SDRStrategy> sdr_strategy, uint32_t device_index, uint32_t ddc_channel_index);
        virtual ~TSRL608A1SDR();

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