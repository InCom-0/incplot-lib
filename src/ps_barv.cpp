#include <incplot-lib_private/plot_steps_common.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using enum Unexp_plotSpecs;
using enum Unexp_plotDrawer;
namespace incstd = incom::standard;


Base::step_rt BarV::initialize_data_views() {

    if (this->dp.labelTS_colID.has_value()) {
        auto dataView = this->ds.get_filteredViewOfData(this->dp.labelTS_colID.value(), this->dp.filterFlags);

        auto create_LOC_storage = [&](auto &var) { this->labelTS_data = std::ranges::to<std::vector>(var); };
        std::visit(create_LOC_storage, dataView);
    }
    else { return std::unexpected(incerr_c::make(INI_labelTS_colID_isNull)); }

    if (this->dp.cat_colID.has_value()) {
        auto dataView = this->ds.get_filteredViewOfData(this->dp.cat_colID.value(), this->dp.filterFlags);

        auto create_LOC_storage = [&](auto &var) { this->cat_data = std::ranges::to<std::vector>(var); };
        std::visit(create_LOC_storage, dataView);
    }

    if (this->dp.values_colIDs.size() == 0) { return std::unexpected(incerr_c::make(INI_values_colIDs_isEmpty)); }
    else {
        auto dataViews = this->ds.get_filteredViewOfData(this->dp.values_colIDs, this->dp.filterFlags);
        for (auto &viewRef : dataViews) {
            auto create_LOC_storage = [&](auto &var) { this->values_data.push_back(std::ranges::to<std::vector>(var)); };
            std::visit(create_LOC_storage, viewRef);
        }
        // Compute row count once so it is not required ad-hoc
        this->data_rowCount = std::visit([&](auto &&varVec) { return varVec.size(); }, this->values_data.at(0));
        if (this->data_rowCount == 0) { return std::unexpected(incerr_c::make(INI_values_rowCount_isZero)); }
    }
    return ok();
}

Base::step_rt BarV::compute_descriptors() {

    // VERTICAL LEFT LABELS SIZE
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {
        // auto &labelColVarRef = this->ds.m_data.at(this->dp.labelTS_colID.value()).variant_data;

        auto olset = [](auto &var) -> size_t {
            if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
                return std::ranges::max(
                    std::views::transform(var, [](auto const &a) { return detail::strlen_utf8(a); }));
            }
            else { return Config::max_sizeOfValueLabels; }
        };

        auto const maxLabelSize = std::visit(olset, this->labelTS_data.value());

        this->labels_verLeftWidth =
            std::min(Config::axisLabels_maxLength_vl,
                     std::min(maxLabelSize,
                              static_cast<size_t>((this->dp.targetWidth.value() - this->pad_left - this->pad_right) / 4)));
    }
    else { this->labels_verLeftWidth = Config::max_valLabelSize; }

    // VERTICAL RIGHT LABELS SIZE
    // Will be used as 'legend' for some types of Plots
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::Scatter>()) {
        // catCol is specified meaning the legend will be uniqued values from that column
        if (this->dp.cat_colID.has_value()) {
            auto create_catIDs_vec = [&](auto &vec) -> std::vector<std::string> {
                auto sortedUniqued = detail::get_sortedAndUniqued(vec);
                if constexpr (std::same_as<typename decltype(sortedUniqued)::value_type, std::string>) {
                    return sortedUniqued;
                }
                else {
                    std::vector<std::string> res;
                    for (auto const &suItem : sortedUniqued) { res.push_back(std::to_string(suItem)); }
                    return res;
                }
            };

            auto   catIDs_vec = std::visit(create_catIDs_vec, this->cat_data.value());
            size_t maxSize =
                std::ranges::max(std::views::transform(catIDs_vec, [](auto const &a) { return a.size(); }));
            this->labels_verRightWidth = std::min(maxSize, Config::axisLabels_maxLength_vr);
        }
        // Else if more than one YvalCols, legend will be column names of those YvalCols
        else if (this->dp.values_colIDs.size() > 1) {
            size_t maxSize = 0;
            for (auto const &colID : this->dp.values_colIDs) {
                maxSize = std::max(maxSize, this->ds.m_data.at(colID).name.size());
            }
            this->labels_verRightWidth = std::min(maxSize, Config::axisLabels_maxLength_vr);
        }
        else { this->labels_verRightWidth = 0; }
    }
    else if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::Multiline>()) {
        if (this->dp.values_colIDs.size() > 1) {
            size_t maxSize = 0;
            for (auto const &colID : this->dp.values_colIDs) {
                maxSize = std::max(maxSize, this->ds.m_data.at(colID).name.size());
            }
            this->labels_verRightWidth = std::min(maxSize, Config::axisLabels_maxLength_vr);
        }
    }
    else { this->labels_verRightWidth = 0; }

    // VERTICAL AXES NAMES ... LEFT always, RIGHT never
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {
        this->axisName_verLeft_bool  = false;
        this->axisName_verRight_bool = false;
    }
    else if (this->dp.values_colIDs.size() > 1) {
        this->axisName_verLeft_bool  = false;
        this->axisName_verRight_bool = false;
    }
    else {
        this->axisName_verLeft_bool  = true;
        this->axisName_verRight_bool = false;
    }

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
    this->axisName_horBottom_bool = true;


    // Labels and axis name top ... probably nothing so keeping 0 size
    // ...

    // Plot area height (-2 is for the 2 horizontal axes positions)
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {

        this->areaHeight = std::visit([](auto &a) { return std::ranges::count_if(a, [](auto &&a2) { return true; }); },
                                     this->values_data.at(0));
    }
    else if (not this->dp.targetHeight.has_value()) {
        if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::Multiline>()) {
            //
            if (not this->dp.availableWidth.has_value() || not this->dp.availableHeight.has_value()) {
                this->areaHeight = std::ceil(this->areaWidth * Config::default_areaWidth2Height_ratio_Multiline);
            }
            else {
                this->areaHeight = this->areaWidth * (static_cast<double>(this->dp.availableHeight.value()) /
                                                    this->dp.availableWidth.value());
            }
        }
        else {
            if (not this->dp.availableWidth.has_value() || not this->dp.availableHeight.has_value()) {
                this->areaHeight = std::ceil(this->areaWidth * Config::default_areaWidth2Height_ratio);
            }
            else {
                this->areaHeight = this->areaWidth * (static_cast<double>(this->dp.availableHeight.value()) /
                                                    this->dp.availableWidth.value());
            }
        }
    }
    else {
        this->areaHeight = static_cast<long long>(this->dp.targetHeight.value()) - this->pad_top -
                          this->axisName_horTop_bool - this->labels_horTop.size() - 2ll - this->labels_horBottom.size() -
                          this->axisName_horBottom_bool - this->pad_bottom;
    }
    if (this->areaHeight < static_cast<long long>(Config::min_areaHeight)) {
        return std::unexpected(incerr_c::make(C_DSC_areaHeight_insufficient));
    }

    // Axes steps
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {
        this->axis_verLeftSteps = this->areaHeight;
    }
    else { this->axis_verLeftSteps = detail::guess_stepsOnVerAxis(this->areaHeight); }


    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarVM>()) {
        this->axis_horBottomSteps = this->areaWidth;
    }
    else { this->axis_horBottomSteps = detail::guess_stepsOnHorAxis(this->areaWidth); }

    // Top and Right axes steps keeping as-is

    return ok();
}

Base::step_rt BarV::compute_axisName_vl() {
    if (this->axisName_verLeft_bool) {
        if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {
            this->axisName_verLeft =
                detail::trim2Size_leadingEnding(this->ds.m_data.at(this->dp.labelTS_colID.value()).name, this->areaHeight);
        }
        else {
            this->axisName_verLeft =
                detail::trim2Size_leadingEnding(this->ds.m_data.at(this->dp.values_colIDs.at(0)).name, this->areaHeight);
        }
    }
    return ok();
}
Base::step_rt BarV::compute_axisName_vr() {
    return ok();
}

Base::step_rt BarV::compute_labels_vl() {

    // Empty label at the top
    this->labels_verLeft.push_back(
        std::string(this->labels_verLeftWidth + Config::axisLabels_padRight_vl, Config::space));

    auto olset = [&](auto &var) -> void {
        for (auto const &rawLabel : var) {
            if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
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
    };

    std::visit(olset, this->labelTS_data.value());

    // Empty label at the bottom
    this->labels_verLeft.push_back(
        std::string(this->labels_verLeftWidth + Config::axisLabels_padRight_vl, Config::space));

    return ok();
}
Base::step_rt BarV::compute_labels_vr() {
    for (int i = 0; i < (this->areaHeight + 2); ++i) { this->labels_verRight.push_back(""); }
    return ok();
}

Base::step_rt BarV::compute_axis_vl() {
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {
        this->axis_verLeft = detail::create_tickMarkedAxis_v(Config::axisFiller_l, Config::axisTick_l, this->areaHeight,
                                                            this->areaHeight, this->dp.colScheme_brightBlack);
    }
    // All else should have vl axis ticks according to numeric values
    else {
        auto tmpAxis = detail::create_tickMarkedAxis_v(Config::axisFiller_l, Config::axisTick_l, this->axis_verLeftSteps,
                                                       this->areaHeight, this->dp.colScheme_brightBlack);
        std::ranges::reverse(tmpAxis);
        this->axis_verLeft = std::move(tmpAxis);
    }
    return ok();
}
Base::step_rt BarV::compute_axis_vr() {
    this->axis_verRight = std::vector(this->areaHeight, std::string(" "));
    return ok();
}


Base::step_rt BarV::compute_axis_ht() {
    this->axis_horTop = std::string(this->areaWidth, ' ');
    return ok();
}
Base::step_rt BarV::compute_axisName_ht() {
    return ok();
}
Base::step_rt BarV::compute_labels_ht() {
    return ok();
}


Base::step_rt BarV::compute_axis_hb() {
    // Axis with ticks is contructed according to num of 'steps' which is the num of ticks and the areaWidth
    this->axis_horBottom =
        detail::create_tickMarkedAxis_h(Config::axisFiller_b, Config::axisTick_b, this->axis_horBottomSteps,
                                        this->areaWidth, this->dp.colScheme_brightBlack);
    return ok();
}
Base::step_rt BarV::compute_axisName_hb() {
    // Name of the FIRST value column
    this->axisName_horBottom =
        detail::trim2Size_leadingEnding(this->ds.m_data.at(this->dp.values_colIDs.at(0)).name, this->areaWidth);
    return ok();
}
Base::step_rt BarV::compute_labels_hb() {

    auto computeLabels = [&](auto &var) -> void {
        if constexpr (std::same_as<std::string, std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            assert(false);
        }
        else {
            size_t const fillerSize = detail::get_axisFillerSize(this->areaWidth, this->axis_horBottomSteps);
            auto const [minV, maxV] = std::ranges::minmax(var);
            auto   stepSize         = (maxV - minV) / static_cast<double>((this->areaWidth));
            size_t placedChars      = 0;

            this->labels_horBottom.push_back(std::string());
            this->labels_horBottom.back().append(this->dp.colScheme_brightBlack);

            // Construct the [0:0] point label
            std::string tempStr = detail::format_toMax5length(minV);
            this->labels_horBottom.back().append(tempStr);
            placedChars += detail::strlen_utf8(tempStr);

            // Construct the tick labels
            for (size_t i = 0; i < this->axis_horBottomSteps; ++i) {
                while (placedChars < (i * (fillerSize + 1) + fillerSize)) {
                    this->labels_horBottom.back().push_back(Config::space);
                    placedChars++;
                }
                tempStr = detail::format_toMax5length(minV + ((i * (fillerSize + 1) + fillerSize) * stepSize));
                this->labels_horBottom.back().append(tempStr);
                placedChars += detail::strlen_utf8(tempStr);
            }

            // Construct the [0:end] point label
            tempStr = detail::format_toMax5length(maxV + stepSize);
            for (size_t i = 0; i < ((this->areaWidth + 2 - placedChars) - detail::strlen_utf8(tempStr)); ++i) {
                this->labels_horBottom.back().push_back(Config::space);
            }
            this->labels_horBottom.back().append(tempStr);
            this->labels_horBottom.back().append(Config::term_setDefault);
        }
    };

    std::visit(computeLabels, this->values_data.at(0));
    return ok();
}


// All corners are simply empty as default ... but can possibly be used for something later if overriden in
// derived
Base::step_rt BarV::compute_corner_tl() {
    if (this->axisName_horTop_bool) {
        this->corner_topLeft.push_back(std::string(this->labels_verLeftWidth +
                                                      (Config::axis_verName_width_vl * this->axisName_verLeft_bool) +
                                                      Config::axisLabels_padRight_vl,
                                                  Config::space));
    }
    for (size_t i = 0; i < this->labels_horTop.size(); ++i) {
        this->corner_topLeft.push_back(std::string(this->labels_verLeftWidth +
                                                      (Config::axis_verName_width_vl * this->axisName_verLeft_bool) +
                                                      Config::axisLabels_padRight_vl,
                                                  Config::space));
    }

    return ok();
}
Base::step_rt BarV::compute_corner_bl() {
    if (this->axisName_horBottom_bool) {
        this->corner_bottomLeft.push_back(std::string(this->labels_verLeftWidth +
                                                         (Config::axis_verName_width_vl * this->axisName_verLeft_bool) +
                                                         Config::axisLabels_padRight_vl,
                                                     Config::space));
    }
    for (size_t i = 0; i < this->labels_horBottom.size(); ++i) {
        this->corner_bottomLeft.push_back(std::string(this->labels_verLeftWidth +
                                                         (Config::axis_verName_width_vl * this->axisName_verLeft_bool) +
                                                         Config::axisLabels_padRight_vl,
                                                     Config::space));
    }
    return ok();
}
Base::step_rt BarV::compute_corner_tr() {
    if (this->axisName_horTop_bool) {
        this->corner_topRight.push_back(std::string(this->labels_verRightWidth +
                                                       (Config::axis_verName_width_vr * this->axisName_verRight_bool) +
                                                       Config::axisLabels_padLeft_vr,
                                                   Config::space));
    }
    for (size_t i = 0; i < this->labels_horTop.size(); ++i) {
        this->corner_topRight.push_back(std::string(this->labels_verRightWidth +
                                                       (Config::axis_verName_width_vr * this->axisName_verRight_bool) +
                                                       Config::axisLabels_padRight_vl,
                                                   Config::space));
    }
    return ok();
}
Base::step_rt BarV::compute_corner_br() {
    if (this->axisName_horBottom_bool) {
        this->corner_bottomRight.push_back(
            std::string(this->labels_verRightWidth + (Config::axis_verName_width_vr * this->axisName_verRight_bool) +
                            Config::axisLabels_padLeft_vr,
                        Config::space));
    }
    for (size_t i = 0; i < this->labels_horBottom.size(); ++i) {
        this->corner_bottomRight.push_back(
            std::string(this->labels_verRightWidth + (Config::axis_verName_width_vr * this->axisName_verRight_bool) +
                            Config::axisLabels_padRight_vl,
                        Config::space));
    }
    return ok();
}
Base::step_rt BarV::compute_areaCorners() {
    if (this->dp.plot_type_name == incstd::typegen::get_typeIndex<plot_structures::BarV>()) {
        this->areaCorner_tl = this->dp.colScheme_brightBlack + Config::areaCorner_tl_barV;
        this->areaCorner_bl = this->dp.colScheme_brightBlack + Config::areaCorner_bl_barV;
        this->areaCorner_tr = this->dp.colScheme_brightBlack + Config::areaCorner_tr;
        this->areaCorner_br = this->dp.colScheme_brightBlack + Config::areaCorner_br;
    }
    else {
        this->areaCorner_tl = this->dp.colScheme_brightBlack + Config::areaCorner_tl;
        this->areaCorner_bl = this->dp.colScheme_brightBlack + Config::areaCorner_bl;
        this->areaCorner_tr = this->dp.colScheme_brightBlack + Config::areaCorner_tr;
        this->areaCorner_br = this->dp.colScheme_brightBlack + Config::areaCorner_br;
    }
    return ok();
}


Base::step_rt BarV::compute_plot_area() {

    auto computePA = [&](auto &var) -> void {
        if constexpr (not std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
            // Non-arithmetic types cannot be plotted as values
            assert(false);
        }
        else {
            auto const [minV, maxV] = std::ranges::minmax(var);
            long long scalingFactor;
            if constexpr (std::is_integral_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(var)>>>) {
                scalingFactor = std::numeric_limits<long long>::max() / (std::max(std::abs(maxV), std::abs(minV)));
            }
            else if constexpr (std::is_floating_point_v<std::ranges::range_value_t<decltype(var)>>) {
                scalingFactor = 1;
            }
            // Is arithmetic but not integral or floating point => impossible
            else { static_assert(false); }

            auto maxV_adj = maxV * scalingFactor;
            auto minV_adj = minV * scalingFactor;
            auto stepSize = (maxV_adj - minV_adj) / (this->areaWidth);


            for (auto const &val : var) {
                long long rpt = (val * scalingFactor - minV_adj) / stepSize;


                ANSI::SGR_builder oneLine = ANSI::SGR_builder().add_string(this->dp.colScheme_fg_rawANSI.front());
                for (long long i = rpt; i > 0; --i) { oneLine.add_string("■"sv); }
                oneLine.reset_all();
                oneLine.add_string(std::string(this->areaWidth - rpt, Config::space));

                this->plotArea.push_back(std::move(oneLine).get());
            }
        }
    };

    std::visit(computePA, this->values_data.at(0));
    return ok();
}

Base::step_rt BarV::compute_footer() {
    if ((not this->dp.display_filtered_bool.has_value()) || this->dp.display_filtered_bool.value() == false) {
        return ok();
    }

    auto filteredCount = std::ranges::count_if(this->dp.filterFlags, [](auto const &ff) { return ff != 0; });
    if (filteredCount == 0) { return ok(); }

    std::string res1{};
    if (std::ranges::any_of(this->dp.filterFlags, [](auto const &ff) { return ff & 0b1; })) {
        res1.push_back('\n');
        res1.append("Warning:\n");
        res1.append("The following rows were filtered out because they contained 'null' values:\n");

        auto enumerated = std::views::transform(this->dp.filterFlags,
                                                [ij = 0uz](auto const &item) mutable {
                                                    return std::tuple_cat(std::make_tuple(ij++), std::tie(item));
                                                }) |
                          std::ranges::to<std::vector>();

        auto viewOfFiltered = std::views::filter(enumerated, [](auto const &pr) { return std::get<1>(pr) & 0b1; }) |
                              std::views::transform([](auto const &pr2) { return std::get<0>(pr2); });

        for (auto const &f_item : viewOfFiltered) {
            res1.append(std::to_string(f_item));
            res1.push_back(',');
            res1.push_back(' ');
        }
        res1.pop_back();
        res1.pop_back();
        res1.push_back('\n');
        this->footer.push_back(res1);
        res1.clear();
    }
    if (std::ranges::any_of(this->dp.filterFlags, [](auto const &ff) { return ff & 0b10; })) {
        res1.append("\n");
        res1.append("Warning:\n");
        res1.append(std::format(
            "The following rows were filtered out because they contained extreme values outside {}σ from mean:\n",
            this->dp.filter_outsideStdDev.value()));

        auto enumerated = std::views::transform(this->dp.filterFlags,
                                                [ij = 0uz](auto const &item) mutable {
                                                    return std::tuple_cat(std::make_tuple(ij++), std::tie(item));
                                                }) |
                          std::ranges::to<std::vector>();

        auto viewOfFiltered = std::views::filter(enumerated, [](auto const &pr) { return std::get<1>(pr) & 0b10; }) |
                              std::views::transform([](auto const &pr2) { return std::get<0>(pr2); });
        for (auto const &f_item : viewOfFiltered) {
            res1.append(std::to_string(f_item));
            res1.push_back(',');
            res1.push_back(' ');
        }
        res1.pop_back();
        res1.pop_back();
        res1.push_back('\n');
        this->footer.push_back(res1);
        res1.clear();
    }

    for (auto const &addInfoLine : this->dp.additionalInfo) {
        this->footer.push_back(addInfoLine);
        this->footer.back().push_back('\n');
    }
    return ok();
}

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom
