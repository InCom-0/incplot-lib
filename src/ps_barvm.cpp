#include <incplot-lib_private/plot_steps_common.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using enum Unexp_plotSpecs;
using enum Unexp_plotDrawer;
namespace incstd = incom::standard;


Base::step_rt BarVM::compute_descriptors() {

    // VERTICAL LEFT LABELS SIZE
    auto olset = [](auto &var) -> size_t {
        if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            return std::ranges::max(std::views::transform(var, [](auto const &a) { return detail::strlen_utf8(a); }));
        }
        else { return Config::max_sizeOfValueLabels; }
    };
    this->labels_verLeftWidth =
        std::min(Config::axisLabels_maxLength_vl,
                 std::min(std::visit(olset, this->labelTS_data.value()),
                          static_cast<size_t>((this->dp.targetWidth.value() - this->pad_left - this->pad_right) / 4)));

    // VERTICAL RIGHT LABELS SIZE
    // Will be used as 'legend' for some types of Plots
    auto selColNameSizes = std::views::transform(
        this->dp.values_colIDs, [&](auto &&colID) { return detail::strlen_utf8(this->ds.m_data.at(colID).name); });

    this->labels_verRightWidth =
        std::min(Config::axisLabels_maxLength_vr,
                 std::min(std::ranges::max(selColNameSizes),
                          static_cast<size_t>((this->dp.targetWidth.value() - this->pad_left - this->pad_right) / 4)));

    // VERTICAL AXES NAMES ... LEFT true if value cols size == 1, RIGHT never

    this->axisName_verLeft_bool  = false;
    this->axisName_verRight_bool = false;

    // PLOT AREA
    // Plot area width (-2 is for the 2 vertical axes positions)
    this->areaWidth = this->dp.targetWidth.value() - this->pad_left -
                     (Config::axis_verName_width_vl * this->axisName_verLeft_bool) - this->labels_verLeftWidth - 2 -
                     this->labels_verRightWidth - (Config::axis_verName_width_vr * this->axisName_verRight_bool) -
                     this->pad_right;
    if (this->areaWidth < static_cast<long long>(Config::min_areaWidth)) {
        return std::unexpected(incerr_c::make(C_DSC_areaWidth_insufficient));
    }

    // LABELS AND AXIS NAME HOR BOTTOM
    if (this->dp.values_colIDs.size() > 1) { this->axisName_horBottom_bool = false; }
    else { this->axisName_horBottom_bool = true; }

    // Labels and axis name top ... probably nothing so keeping 0 size
    // ...

    // PLOT AREA HEIGHT
    this->areaHeight = (this->data_rowCount * this->dp.values_colIDs.size()) + (this->data_rowCount - 1);
    if ((this->areaHeight < static_cast<long long>(Config::min_areaHeight))) {
        return std::unexpected(incerr_c::make(C_DSC_areaHeight_insufficient));
    }
    // if (this->areaHeight > (this->dp.availableHeight.has_value()
    //                            ? (static_cast<long long>(this->dp.availableHeight.value()) - this->pad_top -
    //                               this->axisName_horTop_bool - this->labels_horTop.size() - 2ll -
    //                               this->labels_horBottom.size() - this->axisName_horBottom_bool - this->pad_bottom)
    //                            : std::numeric_limits<long long>::max())) {
    //     return std::unexpected(incerr_c::make(C_DSC_areaHeight_insufficient));
    // }

    // Axes steps
    this->axis_verLeftSteps   = this->data_rowCount - 1;
    this->axis_horBottomSteps = detail::guess_stepsOnHorAxis(this->areaWidth);

    // Top and Right axes steps keeping as-is

    return ok();
}
Base::step_rt BarVM::compute_axisName_vl() {
    if (this->axisName_verLeft_bool) {
        this->axisName_verLeft =
            detail::trim2Size_leadingEnding(this->ds.m_data.at(this->dp.labelTS_colID.value()).name, this->areaHeight);
    }
    return ok();
}
Base::step_rt BarVM::compute_labels_vl() {

    auto olset = [&](auto &var) -> void {
        size_t const cycleSize = this->dp.values_colIDs.size();
        size_t const labelPos  = cycleSize / 2;

        for (auto const &rawLabel : var) {
            // (cycleSize+1) because we need to add additional empty line at the bottom
            for (size_t cycle_i = 0; cycle_i < (cycleSize + 1); ++cycle_i) {
                if (cycle_i == labelPos) {
                    if constexpr (std::same_as<std::string,
                                               std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
                        this->labels_verLeft.push_back(detail::trim2Size_leading(rawLabel, this->labels_verLeftWidth));
                    }
                    else {
                        this->labels_verLeft.push_back(
                            detail::trim2Size_leading(detail::format_toMax5length(rawLabel), this->labels_verLeftWidth));
                    }
                    for (size_t i = 0; i < Config::axisLabels_padRight_vl; ++i) {
                        this->labels_verLeft.back().push_back(Config::space);
                    }
                }
                else {
                    this->labels_verLeft.push_back(
                        std::string(this->labels_verLeftWidth + Config::axisLabels_padRight_vl, Config::space));
                }
            }
        }
    };

    // Empty label at the top
    this->labels_verLeft.push_back(
        std::string(this->labels_verLeftWidth + Config::axisLabels_padRight_vl, Config::space));

    std::visit(olset, this->labelTS_data.value());

    // No empty label at the bottom because its part of the loop above

    return ok();
}
// labels_vr are actually the legend here
Base::step_rt BarVM::compute_labels_vr() {

    // Categories are specified by column names
    if (this->dp.values_colIDs.size() > 1) {
        // horTop axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));

        size_t lineID = 0;
        for (; lineID < this->dp.values_colIDs.size(); ++lineID) {
            this->labels_verRight.push_back(
                std::string(Config::axisLabels_padLeft_vr, Config::space)
                    .append(this->dp.colScheme_fg_rawANSI.at(lineID))
                    .append(detail::trim2Size_ending(this->ds.m_data.at(this->dp.values_colIDs.at(lineID)).name,
                                                     this->labels_verRightWidth))
                    .append(Config::term_setDefault));
        }
        for (; lineID < (static_cast<size_t>(this->areaHeight) - this->dp.values_colIDs.size()); ++lineID) {
            this->labels_verRight.push_back(
                std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
        }
        if ((static_cast<size_t>(this->areaHeight) >
             (Config::axisLabels_sizeMultipleForMultilegend_legend_vr * this->dp.values_colIDs.size()))) {
            for (size_t lineID_2 = 0; lineID_2 < this->dp.values_colIDs.size(); ++lineID, ++lineID_2) {
                this->labels_verRight.push_back(
                    std::string(Config::axisLabels_padLeft_vr, Config::space)
                        .append(this->dp.colScheme_fg_rawANSI.at(lineID_2))
                        .append(detail::trim2Size_ending(this->ds.m_data.at(this->dp.values_colIDs.at(lineID_2)).name,
                                                         this->labels_verRightWidth))
                        .append(Config::term_setDefault));
            }
        }
        else {
            for (; lineID < static_cast<size_t>(this->areaHeight); ++lineID) {
                this->labels_verRight.push_back(
                    std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
            }
        }


        // horBottom axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
    }

    // If no categories then all VR labels are empty strings
    else {
        for (int i = 0; i < (this->areaHeight + 2); ++i) { this->labels_verRight.push_back(""); }
    }

    return ok();
}

Base::step_rt BarVM::compute_labels_hb() {

    auto computeLabels = [&](double const &minV, double const &maxV) -> void {
        size_t const fillerSize  = detail::get_axisFillerSize(this->areaWidth, this->axis_horBottomSteps);
        auto         stepSize    = ((maxV - minV) / this->areaWidth);
        size_t       placedChars = 0;

        this->labels_horBottom.push_back(std::string());
        this->labels_horBottom.back().append(this->dp.colScheme_brightBlack);

        // Construct the [0:0] point label == minV
        std::string tempStr = detail::format_toMax5length(minV);
        this->labels_horBottom.back().append(tempStr);
        placedChars += detail::strlen_utf8(tempStr);

        // Construct the tick labels
        for (size_t i = 0; i < this->axis_horBottomSteps; ++i) {
            tempStr = detail::format_toMax5length(minV + ((i + 1) * (fillerSize + 1) * stepSize));

            while (placedChars < (i * (fillerSize + 1) + fillerSize + (tempStr.size() < 3) - (tempStr.size() > 4))) {
                this->labels_horBottom.back().push_back(Config::space);
                placedChars++;
            }

            this->labels_horBottom.back().append(tempStr);
            placedChars += detail::strlen_utf8(tempStr);
        }

        // Construct the [0:end] point label
        tempStr = detail::format_toMax5length(maxV);
        for (size_t i = 0; i < ((this->areaWidth + 2 - placedChars) - detail::strlen_utf8(tempStr)); ++i) {
            this->labels_horBottom.back().push_back(Config::space);
        }
        this->labels_horBottom.back().append(tempStr);
        this->labels_horBottom.back().append(Config::term_setDefault);
    };

    auto [minV, maxV] = incom::standard::algos::compute_minMaxMulti(this->values_data);
    computeLabels(minV, maxV);

    return ok();
}
Base::step_rt BarVM::compute_plot_area() {

    auto const [minV, maxV]         = incom::standard::algos::compute_minMaxMulti(this->values_data);
    auto const        bigStepSize   = (maxV - minV) / (this->areaWidth);
    auto const        smallStepSize = bigStepSize / 8;
    size_t const      skipSize      = this->values_data.size() + 1;
    std::string const emptyPlotLine(this->areaWidth, Config::space);

    // Series count * row count + 'empty lines' (row count - 1)
    this->plotArea =
        std::vector((this->values_data.size() * this->data_rowCount) + this->data_rowCount - 1, std::string{""});

    auto computePA = [&, seriesID = 0uz](auto &var) mutable -> void {
        if constexpr (not std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            // Non-arithmetic types cannot be plotted as values
            assert(false);
        }
        else {
            std::u32string tmp_u32string;
            for (size_t rowID = 0; auto const &val : var) {
                long long const bigSteps   = (val - minV) / bigStepSize;
                long long const smallSteps = ((val - minV) - (bigSteps * bigStepSize)) / smallStepSize;

                size_t barsPlaced = 1;
                for (long long i = bigSteps; i > 0; --i) {
                    tmp_u32string.push_back(Config::blocks_hor[8]);
                    barsPlaced++;
                }
                tmp_u32string.push_back(Config::blocks_hor[smallSteps]);

                for (; barsPlaced < this->areaWidth; ++barsPlaced) { tmp_u32string.push_back(Config::blocks_hor[0]); }

                if (rowID != 0 && seriesID == 0) {
                    this->plotArea.at((rowID * skipSize) - 1).append(Config::term_setDefault);
                    this->plotArea.at((rowID * skipSize) - 1).append(emptyPlotLine);
                }

                this->plotArea.at((rowID * skipSize) + seriesID)
                    .append(ANSI::SGR_builder()
                                .add_string(this->dp.colScheme_fg_rawANSI.at(seriesID))
                                .add_string(detail::convert_u32u8(tmp_u32string))
                                .reset_all()
                                .get());

                tmp_u32string.clear();
                rowID++;
            }
        }
        seriesID++;
    };

    for (auto const &varVec : this->values_data) { std::visit(computePA, varVec); }
    return ok();
}

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom
