#include <incplot-lib_private/plot_steps_common.hpp>
#include <incplot-lib_private/braille_drawer.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using enum Unexp_plotSpecs;
using enum Unexp_plotDrawer;
namespace incstd = incom::standard;


Base::step_rt Scatter::compute_axisName_vl() {
    if (this->axisName_verLeft_bool) {
        if (this->dp.values_colIDs.size() == 1) {
            this->axisName_verLeft =
                detail::trim2Size_leadingEnding(this->ds.m_data.at(this->dp.values_colIDs.at(0)).name, this->areaHeight);
        }
    }
    return ok();
}

Base::step_rt Scatter::compute_labels_vl() {
    // This step is also inherited by BarHM, which uses eight vertical substeps.
    size_t const characterVerResolution =
        ((typeid(*this) == typeid(Scatter) || typeid(*this) == typeid(Multiline)) ? 4 : 8);

    auto getValLabels = [&](size_t areaLength, size_t const &labelsWidth, size_t const padRight, size_t const padLeft) {
        auto const  fillerLength = detail::get_axisFillerSize(areaLength, this->axis_verLeftSteps);
        std::string filler(labelsWidth, Config::space);

        // Min and Max are not actually at the position of horizontal axes, but one smallStep below and above
        auto [minVal, maxVal] = incom::standard::algos::compute_minMaxMulti(this->values_data);

        auto stepSize = (maxVal - minVal) / (areaLength - (1 / characterVerResolution));
        minVal        = minVal - (stepSize / characterVerResolution);
        maxVal        = maxVal + (stepSize / characterVerResolution);

        // Construct with 'left padding' in place
        std::vector<std::string> res(areaLength + 2,
                                     std::string(padLeft, Config::space).append(this->dp.colScheme_brightBlack));

        // Value label of 'zero point'
        res.front().append(detail::trim2Size_leading(detail::format_toMax5length(minVal), labelsWidth));

        for (size_t id = 0; id < this->axis_verLeftSteps; ++id) {
            for (size_t fillID = 0; fillID < fillerLength; ++fillID) {
                res.at(id * (fillerLength + 1) + fillID + 1).append(filler);
            }
            // Value label at the current position
            res.at((id + 1) * (fillerLength + 1))
                .append(detail::trim2Size_leading(
                    detail::format_toMax5length(minVal + (stepSize * (id + 1) * (fillerLength + 1))), labelsWidth));
        }

        // Filler up to 'max point'
        for (size_t i = this->axis_verLeftSteps * (fillerLength + 1) + 1; i < res.size() - 1; ++i) {
            res.at(i).append(filler);
        }

        // Value label of 'max point'
        res.back().append(detail::trim2Size_leading(detail::format_toMax5length(maxVal), labelsWidth));
        for (auto &line : res) {
            for (size_t i = 0; i < padRight; ++i) { line.push_back(Config::space); }
        }
        std::ranges::reverse(res);
        return res;
    };

    this->labels_verLeft = getValLabels(this->areaHeight, this->labels_verLeftWidth, Config::axisLabels_padRight_vl, 0);
    return ok();
}
// labels_vr are actually the legend here
Base::step_rt Scatter::compute_labels_vr() {

    // Categories are specified by catColID
    if (this->dp.cat_colID.has_value()) {
        auto create_catIDs_vec = [&](auto &view) -> std::vector<std::string> {
            auto sortedUniqued = detail::get_sortedAndUniqued(view);
            if constexpr (std::same_as<std::string,
                                       std::ranges::range_value_t<std::remove_cvref_t<decltype(sortedUniqued)>>>) {
                return sortedUniqued;
            }
            else {
                std::vector<std::string> res;
                for (auto const &suItem : sortedUniqued) { res.push_back(std::to_string(suItem)); }
                return res;
            }
        };
        auto uniquedCats_vec = std::visit(create_catIDs_vec, this->cat_data.value());
        // horTop axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));

        for (size_t lineID = 0; lineID < static_cast<size_t>(this->areaHeight); ++lineID) {
            if (lineID < uniquedCats_vec.size()) {
                this->labels_verRight.push_back(
                    std::string(Config::axisLabels_padLeft_vr, Config::space)
                        .append(this->dp.colScheme_fg_rawANSI.at(lineID))
                        .append(detail::trim2Size_ending(uniquedCats_vec.at(lineID), this->labels_verRightWidth))
                        .append(Config::term_setDefault));
            }
            else {
                this->labels_verRight.push_back(
                    std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
            }
        }
        // horBottom axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
    }

    // Categories are specified by column names
    else if (this->dp.values_colIDs.size() > 1) {
        // horTop axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));

        for (size_t lineID = 0; lineID < static_cast<size_t>(this->areaHeight); ++lineID) {
            if (lineID < (this->dp.values_colIDs.size())) {
                this->labels_verRight.push_back(
                    std::string(Config::axisLabels_padLeft_vr, Config::space)
                        .append(this->dp.colScheme_fg_rawANSI.at(lineID))
                        .append(detail::trim2Size_ending(this->ds.m_data.at(this->dp.values_colIDs.at(lineID)).name,
                                                         this->labels_verRightWidth))
                        .append(Config::term_setDefault));
            }
            else {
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

Base::step_rt Scatter::compute_axis_vr() {
    this->axis_verRight = detail::create_tickMarkedAxis_v(Config::axisFiller_r, Config::axisTick_r, 0, this->areaHeight,
                                                         this->dp.colScheme_brightBlack);
    return ok();
}

Base::step_rt Scatter::compute_axis_ht() {
    for (long long i = 0; i < this->areaWidth; ++i) { this->axis_horTop.append(Config::axisFiller_t); }
    return ok();
}

Base::step_rt Scatter::compute_axisName_hb() {
    // Name of the TS column
    this->axisName_horBottom =
        detail::trim2Size_leadingEnding(this->ds.m_data.at(this->dp.labelTS_colID.value()).name, this->areaWidth);
    return ok();
}
Base::step_rt Scatter::compute_labels_hb() {

    auto computeLabels = [&](double const &minV, double const &maxV) -> void {
        size_t const fillerSize  = detail::get_axisFillerSize(this->areaWidth, this->axis_horBottomSteps);
        auto         stepSize    = ((maxV - minV) / ((2 * this->areaWidth) - 1)) * 2;
        size_t       placedChars = 0;

        this->labels_horBottom.push_back(std::string());
        this->labels_horBottom.back().append(this->dp.colScheme_brightBlack);

        // Construct the [0:0] point label (minV - stepsize to make the first label one below the minV)
        std::string tempStr = detail::format_toMax5length(minV - stepSize);
        this->labels_horBottom.back().append(tempStr);
        placedChars += detail::strlen_utf8(tempStr);

        // Construct the tick labels
        for (size_t i = 0; i < this->axis_horBottomSteps; ++i) {
            tempStr = detail::format_toMax5length((minV - stepSize) + ((i + 1) * (fillerSize + 1) * stepSize));

            while (placedChars < (i * (fillerSize + 1) + fillerSize + (tempStr.size() < 3) - (tempStr.size() > 4))) {
                this->labels_horBottom.back().push_back(Config::space);
                placedChars++;
            }

            this->labels_horBottom.back().append(tempStr);
            placedChars += detail::strlen_utf8(tempStr);
        }

        // Construct the [0:end] point label
        tempStr = detail::format_toMax5length(maxV + (stepSize / 2));
        for (size_t i = 0; i < ((this->areaWidth + 2 - placedChars) - detail::strlen_utf8(tempStr)); ++i) {
            this->labels_horBottom.back().push_back(Config::space);
        }
        this->labels_horBottom.back().append(tempStr);
        this->labels_horBottom.back().append(Config::term_setDefault);
    };

    auto [minV, maxV] = incom::standard::algos::compute_minMaxMulti(this->labelTS_data.value());
    computeLabels(minV, maxV);

    return ok();
}
Base::step_rt Scatter::compute_plot_area() {

    std::optional<std::vector<size_t>> opt_catIDs_vec = std::nullopt;
    if (this->dp.cat_colID.has_value()) {
        auto create_catIDs_vec = [&](auto &vec) -> std::vector<size_t> {
            auto                catVals_uniqued = detail::get_sortedAndUniqued(vec);
            std::vector<size_t> catIDs_vec;

            for (auto const &catVal : vec) {
                // Push_back catValue's designated ID into a dedicated vector
                catIDs_vec.push_back(std::ranges::find_if(catVals_uniqued, [&](auto const &a) { return a == catVal; }) -
                                     catVals_uniqued.begin());
            }
            return catIDs_vec;
        };

        opt_catIDs_vec = std::visit(create_catIDs_vec, this->cat_data.value());
    }

    this->plotArea =
        detail::BrailleDrawer::drawPoints(this->areaWidth, this->areaHeight, this->labelTS_data, this->values_data,
                                          opt_catIDs_vec, this->dp.colScheme, this->dp.colOrder);

    return ok();
}

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom
