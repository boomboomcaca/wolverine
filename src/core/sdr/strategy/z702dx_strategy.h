/**
 * @file z702dx_strategy.h
 * @author Chen Peng
 * @brief Strategy api wrapper for Z702DX digital sampling card.
 * @version 0.1
 * @date 2023-11-13
 *
 * @copyright Copyright (c) 2023 FFuture.
 *
 */

#ifndef CORE_SDR_STRATEGY_Z702DX_STRATEGY_H__
#define CORE_SDR_STRATEGY_Z702DX_STRATEGY_H__

#include "core/sdr/sdr_strategy.h"

#ifdef Z702DX

namespace core {

    class Z702DXStrategy : public SDRStrategy {
      private:
        static int __device_fd;

      public:
        Z702DXStrategy(uint32_t device_index, uint32_t ddc_channel_index);
        virtual ~Z702DXStrategy();

        bool set_sampling_mode(SamplingMode value) override;
        bool set_sampling_data_type(SamplingDataType value) override;
        bool set_sampling_trigger_mode(SamplingTriggerMode value) override;
        bool set_sampling_upside_down(bool value) override;
        bool set_window_type_of_fft_mode(Window value) override;
        bool set_detection_of_fft_mode(InnerDetection value, uint32_t time) override;
        bool set_data_count(uint32_t valid_count, uint32_t invalid_count) override;

        bool open_device() override;
        bool close_device() override;
        bool reset_device() override;
        bool start() override;
        bool stop() override;
        bool send_antenna_code(uint32_t port_number, AntennaType antenna_type, const int32_t *code, uint32_t code_length) const override;
        bool set_rf_steady_time(uint32_t time) override;

        bool set_data_callback_handler(std::function<int(int, void *, int, bool)> handler) override;

        bool set_rf_code(uint32_t rf_control_count, uint64_t code, uint32_t code_bits_length) override;
        bool get_rf_result_code(uint64_t code, uint32_t code_bits_length, uint64_t &result_code) override;

        bool set_rf_codes(uint32_t rf_control_count, const uint64_t *codes, const int32_t *antenna_codes, const uint8_t *sampling_upside_down, uint32_t count, uint32_t code_bits_length) override;

        bool set_if_frequency(uint64_t frequency) override;
        bool set_if_bandwidth(uint64_t bandwidth) override;
        bool set_if_bandwidth(uint32_t bandwidth_index) override;
    };

}

#endif

#endif