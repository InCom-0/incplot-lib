#include <incplot-lib_private/plot_steps_common.hpp>
#include <incplot-lib_private/braille_drawer.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using enum Unexp_plotSpecs;
using enum Unexp_plotDrawer;
namespace incstd = incom::standard;


Base::step_rt Multiline::compute_axis_vr() {
    this->axis_verRight = std::vector(this->areaHeight, std::string(" "));
    return ok();
}

Base::step_rt Multiline::compute_axis_ht() {

    this->axis_horTop = std::string(this->areaWidth, ' ');
    return ok();
}

Base::step_rt Multiline::compute_plot_area() {

    this->plotArea = detail::BrailleDrawer::drawLines(this->areaWidth, this->areaHeight, this->labelTS_data.value(),
                                                     this->values_data, this->dp.colScheme, this->dp.colOrder);
    return ok();
}

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom
