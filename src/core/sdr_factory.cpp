#include "sdr_factory.h"
#include "cfg/configurator.h"
#include "core/sdr/module/lx26g8n_sdr.h"
#include "core/sdr/module/lxc702bx_sdr.h"
#include "core/sdr/module/tsrl608a1_sdr.h"
#include "core/sdr/strategy/z501bx_strategy.h"
#include "core/sdr/strategy/z502ax_strategy.h"
#include "core/sdr/strategy/z702bx_strategy.h"
#include "core/sdr/strategy/z702dx_strategy.h"

using namespace cfg;

namespace core {
    std::unique_ptr<SDR> SDRFactory::create_sdr(uint32_t device_index, uint32_t ddc_channel_index) {
        auto temp_channel_count = cfg::Configurator::get_instance().get_channel_count();
        auto temp_model_name = cfg::Configurator::get_instance().get_radio_frequency_model();
        std::transform(temp_model_name.begin(), temp_model_name.end(), temp_model_name.begin(), ::tolower);

        std::unique_ptr<SDRStrategy> sdr_strategy = nullptr;
#ifdef Z501BX
        sdr_strategy = std::make_unique<Z501BXStrategy>(device_index, ddc_channel_index);
#elif defined(Z502AX)
        sdr_strategy = std::make_unique<Z502AXStrategy>(device_index, ddc_channel_index);
#elif defined(Z702BX)
        sdr_strategy = std::make_unique<Z702BXStrategy>(device_index, ddc_channel_index);
#elif defined(Z702DX)
        sdr_strategy = std::make_unique<Z702DXStrategy>(device_index, ddc_channel_index);
#endif
        if (!sdr_strategy) {
            return nullptr;
        }

        std::unique_ptr<SDR> sdr = nullptr;
        if (temp_model_name == "tsrl608a1") {
            sdr = std::make_unique<TSRL608A1SDR>(std::move(sdr_strategy), device_index, ddc_channel_index);
        } else if (temp_model_name == "lxc702bx" || temp_model_name == "lxsysm311") {
            sdr = std::make_unique<LXC702BXSDR>(std::move(sdr_strategy), device_index, ddc_channel_index);
        } else if (temp_model_name == "lx26g8n") {
            sdr = std::make_unique<LX26G8NSDR>(std::move(sdr_strategy), device_index, ddc_channel_index);
        }

        if (!sdr || (sdr->share_rf_local_oscillator() && temp_channel_count > sdr->get_rf_input_count())) {
            return nullptr;
        }
        return sdr;
    }
}