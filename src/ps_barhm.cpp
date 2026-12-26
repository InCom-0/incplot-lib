#include <incplot-lib_private/plot_steps_common.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using enum Unexp_plotSpecs;
using enum Unexp_plotDrawer;
namespace incstd = incom::standard;


Base::step_rt BarHM::compute_descriptors() {

    // VERTICAL LEFT LABELS SIZE
    this->labels_verLeftWidth = Config::max_valLabelSize;

    // VERTICAL RIGHT LABELS SIZE
    // Will be used as 'legend' for some types of Plots
    auto selColNameSizes = std::views::transform(
        this->dp.values_colIDs, [&](auto &&colID) { return detail::strlen_utf8(this->ds.m_data.at(colID).name); });

    // Special case when the only one value column or when the plot type is 'stacked'
    size_t const oneGroupWidth = (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarHS>())
                                     ? 1
                                     : this->values_data.size();

    // PLOT AREA
    this->areaWidth =
        ((this->data_rowCount * oneGroupWidth) + (oneGroupWidth == 1 ? this->data_rowCount - 1 : 2 * this->data_rowCount));
    if (this->areaWidth < static_cast<long long>(Config::min_areaWidth_BarHM)) {
        return std::unexpected(incerr_c::make(C_DSC_areaWidth_insufficient));
    }

    // HLPR (-2 is for the 2 vertical axes positions)
    size_t tarWidth_exLegend = this->areaWidth + this->pad_left +
                               (Config::axis_verName_width_vl * this->axisName_verLeft_bool) + this->labels_verLeftWidth +
                               2ll + (Config::axis_verName_width_vr * this->axisName_verRight_bool) + this->pad_right;

    this->labels_verRightWidth =
        std::min(Config::axisLabels_maxLength_vr,
                 std::min(std::ranges::max(selColNameSizes),
                          static_cast<size_t>(this->dp.targetWidth.value() - tarWidth_exLegend)));

    // VERTICAL AXES NAMES ... LEFT if values col size == 1, RIGHT never
    if (this->dp.values_colIDs.size() > 1) { this->axisName_verLeft_bool = false; }
    else { this->axisName_verLeft_bool = true; }
    this->axisName_verRight_bool = false;


    // this->areaWidth = this->dp.targetWidth.value() - this->pad_left -
    //                  (Config::axis_verName_width_vl * this->axisName_verLeft_bool) - this->labels_verLeftWidth - 2ll -
    //                  this->labels_verRightWidth - (Config::axis_verName_width_vr * this->axisName_verRight_bool) -
    //                  this->pad_right;

    // LABELS AND AXIS NAME HOR BOTTOM
    this->axisName_horBottom_bool = true;

    // LABELS AND AXIS NAME HOR TOP ... probably nothing so keeping 0 size
    // ...

    // PLOT AREA HEIGHT
    if (not this->dp.targetHeight.has_value()) {
        if (not this->dp.availableWidth.has_value() || not this->dp.availableHeight.has_value()) {
            this->areaHeight = std::ceil(this->areaWidth * Config::default_areaWidth2Height_ratio);
        }
        else {
            this->areaHeight = this->areaWidth *
                              (static_cast<double>(this->dp.availableHeight.value()) / this->dp.availableWidth.value());
        }
    }
    else {
        auto olset = [](auto &var) -> size_t {
            if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
                return std::ranges::max(
                    std::views::transform(var, [](auto const &a) { return detail::strlen_utf8(a); }));
            }
            else if constexpr (std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
                return Config::max_sizeOfValueLabels;
            }
            else { static_assert(false); } // This should never be instantiated
        };
        auto const realMaxLabelSize = std::visit(olset, this->labelTS_data.value());
        bool const is_barHS = this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarHS>();

        // If max label size is small enough we will make all 1 width vertical (usually used for arithmetic values)
        bool const   pureVertical = (realMaxLabelSize <= Config::max_sizeOfValueLabels) || is_barHS;
        size_t const labelWidth   = pureVertical ? 1 : this->values_data.size();

        // '(realMaxLabelSize + labelWidth - 1) / labelWidth)' means rounded up to nearest integer
        size_t const labelHeight =
            std::min(Config::axisLabels_maxHeight_hb, (realMaxLabelSize + labelWidth - 1) / labelWidth);


        this->areaHeight = static_cast<long long>(this->dp.targetHeight.value()) - this->pad_top -
                          this->axisName_horTop_bool - this->labels_horTop.size() - 2ll - labelHeight -
                          this->axisName_horBottom_bool - this->pad_bottom;
    }
    if (this->areaHeight < static_cast<long long>(Config::min_areaHeight)) {
        return std::unexpected(incerr_c::make(C_DSC_areaHeight_insufficient));
    }

    // Axes steps

    this->axis_verLeftSteps   = detail::guess_stepsOnVerAxis(this->areaHeight);
    this->axis_horBottomSteps = this->data_rowCount - 1;

    // Top and Right axes steps keeping as-is

    return ok();
}

Base::step_rt BarHM::compute_axis_hb() {
    this->axis_horBottom.append(this->dp.colScheme_brightBlack);
    for (size_t id = 0; id < this->areaWidth; ++id) { this->axis_horBottom.append(Config::axisFiller_b); }
    return ok();
};
Base::step_rt BarHM::compute_labels_vr() {

    // Categories are specified by column names
    if (this->dp.values_colIDs.size() > 1) {
        // horTop axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));

        size_t lineID = 0;
        for (; lineID < this->dp.values_colIDs.size(); ++lineID) {
            if (lineID == this->areaHeight) { break; }
            this->labels_verRight.push_back(
                std::string(Config::axisLabels_padLeft_vr, Config::space)
                    .append(this->dp.colScheme_fg_rawANSI.at(lineID))
                    .append(detail::trim2Size_ending(this->ds.m_data.at(this->dp.values_colIDs.at(lineID)).name,
                                                     this->labels_verRightWidth))
                    .append(Config::term_setDefault));
        }
        if (((this->areaHeight) - static_cast<long long>(this->dp.values_colIDs.size())) > 0) {
            for (; lineID < (static_cast<size_t>(this->areaHeight) - this->dp.values_colIDs.size()); ++lineID) {
                this->labels_verRight.push_back(
                    std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
            }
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

Base::step_rt BarHM::compute_labels_hb() {
    auto olset = [](auto &var) -> size_t {
        if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            return std::ranges::max(std::views::transform(var, [](auto const &a) { return detail::strlen_utf8(a); }));
        }
        else if constexpr (std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            return Config::max_sizeOfValueLabels;
        }
        else { static_assert(false); } // This should never be instantiated
    };
    auto const realMaxLabelSize = std::visit(olset, this->labelTS_data.value());
    bool const is_barHS         = this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarHS>();

    // If max label size is small enough we will make all 1 width vertical (usually used for arithmetic values)
    bool const   pureVertical = (realMaxLabelSize <= Config::max_sizeOfValueLabels) || is_barHS;
    size_t const labelWidth   = pureVertical ? 1 : this->values_data.size();

    // '(realMaxLabelSize + labelWidth - 1) / labelWidth)' means rounded up to nearest integer
    size_t const labelHeight =
        std::min(Config::axisLabels_maxHeight_hb, (realMaxLabelSize + labelWidth - 1) / labelWidth);

    size_t const labelCharCount    = labelHeight * labelWidth;
    bool const   doubleSpace       = is_barHS ? false : this->values_data.size() > 1;
    size_t const label_startHorPos = (is_barHS || (not pureVertical)) ? 0uz : this->values_data.size() / 2;

    bool const negAdjust = (((this->values_data.size() % 2) == 0) && (label_startHorPos != 0)) ? true : false;


    auto computeLabels = [&](auto &var) -> void {
        std::ranges::fill_n(std::back_inserter(this->labels_horBottom), labelHeight,
                            std::string{this->dp.colScheme_brightBlack});
        for (auto &lab_line : this->labels_horBottom) { lab_line.push_back(Config::space); }
        if (doubleSpace) {
            for (auto &lab_line : this->labels_horBottom) { lab_line.push_back(Config::space); }
        }

        std::vector<std::string> tmpHolder;
        if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            // TODO: Once on GCC 15 (or supporting) use std::from_range based constructor
            auto view = std::views::transform(
                var, [&](auto &&oneValue) { return detail::trim2Size_ending(oneValue, labelCharCount); });

            tmpHolder = std::vector<std::string>(view.begin(), view.end());
        }
        else if constexpr (std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            // TODO: Once on GCC 15 (or supporting) use std::from_range based constructor
            auto view = std::views::transform(var, [&](auto &&oneValue) {
                return detail::trim2Size_ending(detail::format_toMax5length(oneValue), labelCharCount);
            });
            tmpHolder = std::vector<std::string>(view.begin(), view.end());
        }
        else { static_assert(false); } // This should never be instantiated

        for (size_t startOffset = 0; auto &res_oneLine : this->labels_horBottom) {
            for (auto const &tmpLine : tmpHolder) {
                res_oneLine.append(label_startHorPos, Config::space);
                auto const first = detail::conv_utf8CharCount_to_charCount(tmpLine, startOffset);
                auto const last  = detail::conv_utf8CharCount_to_charCount(tmpLine, startOffset + labelWidth);
                res_oneLine.append(tmpLine, first, last - first);
                res_oneLine.append(label_startHorPos + 1 + doubleSpace - negAdjust, Config::space);
            }
            if (doubleSpace) { res_oneLine.pop_back(); }
            startOffset += labelWidth;
        }
    };
    std::visit(computeLabels, this->labelTS_data.value());

    // Add one space at the end of each label line (aligned with vertical right axis)
    // Set terminal colour back to default on each line
    if (this->values_data.size() > 1) {
        for (auto &labelLine : this->labels_horBottom) { labelLine.push_back(Config::space); }
    }
    for (auto &labelLine : this->labels_horBottom) {
        labelLine.push_back(Config::space);
        labelLine.append(Config::term_setDefault);
    }


    return ok();
}

Base::step_rt BarHM::compute_plot_area() {

    auto [minV, maxV]        = incom::standard::algos::compute_minMaxMulti(this->values_data);
    auto const bigStepSize   = (maxV - minV) / (this->areaHeight - 0.125);
    auto const smallStepSize = bigStepSize / 8;
    minV                     = minV - (bigStepSize / 8);

    this->plotArea = std::vector(static_cast<size_t>(this->areaHeight), std::string{});
    if (this->values_data.size() > 1) {
        for (auto &pa_line : this->plotArea) { pa_line.push_back(Config::space); }
    }

    // levels: 0 = valuesCols, 1 = rowIDs_inPlot, 2 = lineOfVals
    std::vector symbolVects(this->values_data.size(), std::vector(this->areaHeight, std::vector<size_t>{}));

    for (size_t valColID = 0; auto const &valCol : this->values_data) {

        auto symbolVectorCreator = [&](auto const &valCol) {
            if constexpr (std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(valCol)>>>) {
                auto &symbolVecOfRows = symbolVects.at(valColID);
                for (size_t rowID_ID = 0; auto &symbol_oneRow : std::views::reverse(symbolVecOfRows)) {
                    auto const bottomLvl = minV + (rowID_ID * bigStepSize);
                    for (auto const &oneValue : valCol) {
                        if (oneValue < bottomLvl) { symbol_oneRow.push_back(0uz); }
                        else if (oneValue >= (bottomLvl + bigStepSize)) { symbol_oneRow.push_back(8uz); }
                        else { symbol_oneRow.push_back((oneValue - bottomLvl) / smallStepSize); }
                    }
                    rowID_ID++;
                }
            }
            else { assert(false); }
        };

        std::visit(symbolVectorCreator, valCol);
        valColID++;
    }

    bool const doubleSpace = this->values_data.size() > 1;

    for (size_t resLineID = 0; auto &resLine : this->plotArea) {
        for (size_t col_inPlotID = 0; col_inPlotID < this->data_rowCount; ++col_inPlotID) {
            for (size_t valColID = 0; valColID < this->values_data.size(); ++valColID) {
                resLine.append(this->dp.colScheme_fg_rawANSI.at(valColID));
                resLine.append(Config::blocks_ver_str.at(symbolVects[valColID][resLineID][col_inPlotID]));
            }
            for (size_t i = 0; i < 1 + doubleSpace; ++i) { resLine.push_back(Config::space); }
        }
        for (size_t i = 0; i < 1 + doubleSpace; ++i) { resLine.pop_back(); }
        resLine.append(Config::term_setDefault);
        resLineID++;
    }
    if (this->values_data.size() > 1) {
        for (auto &pa_line : this->plotArea) { pa_line.push_back(Config::space); }
    }


    return ok();
}

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom
