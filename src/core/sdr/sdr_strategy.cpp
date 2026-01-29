#include "sdr_strategy.h"

namespace core {
    SDRStrategy::SDRStrategy(uint32_t device_index, uint32_t ddc_channel_index)
        : __device_index(device_index),
          __ddc_channel_index(ddc_channel_index),
          __sampling_mode(SamplingMode::None),
          __sampling_data_type(SamplingDataType::None),
          __sampling_trigger_mode(SamplingTriggerMode::None),
          __window_type_of_fft_mode(Window::None),
          __valid_data_count(0),
          __invalid_data_count(0),
          __rf_steady_time(0),
          __frequency(0),
          __bandwidth(0),
          __bandwidth_index(999) {
    }

    SDRStrategy::~SDRStrategy() {}
}
