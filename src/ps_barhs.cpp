#include <incplot-lib_private/plot_steps_common.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using enum Unexp_plotSpecs;
using enum Unexp_plotDrawer;
namespace incstd = incom::standard;


Base::step_rt BarHS::compute_labels_vl() {

    auto stackedIniRng = std::ranges::fold_left(
        this->values_data, std::vector<double>(this->data_rowCount, 0.0), [](auto &&ini, auto const &oneVarCol) {
            auto ol = [&](auto &vc) -> std::vector<double> {
                if constexpr (std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(vc)>>>) {
                    for (size_t i = 0; auto const &oneVal : vc) { ini[i++] += oneVal; }
                    return ini;
                }
                else { assert(false); }
                std::unreachable();
            };

            return std::visit(ol, oneVarCol);
        });

    auto       maxVal = std::ranges::max(std::vector<double>(stackedIniRng.begin(), stackedIniRng.end()));
    auto const minVal = 0.0;


    auto getValLabels = [&](size_t areaLength, size_t const &labelsWidth, size_t const padRight, size_t const padLeft) {
        auto const  fillerLength = detail::get_axisFillerSize(areaLength, this->axis_verLeftSteps);
        std::string filler(labelsWidth, Config::space);

        auto stepSize = (maxVal - minVal) / (areaLength);
        maxVal        = maxVal + (stepSize / 8);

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
Base::step_rt BarHS::compute_labels_vr() {
    // We know that catCol must be nullopt here (from 'DesiredPlot::guess_catCol')

    // Categories must be specified by column names
    if (this->dp.values_colIDs.size() > 1) {
        // horTop axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));

        size_t lineID = 0;

        for (auto const &[ansi_col, colID] : std::views::zip(
                 (std::views::reverse(std::views::take(this->dp.colScheme_fg_rawANSI, this->dp.values_colIDs.size()))),
                 std::views::reverse(this->dp.values_colIDs))) {
            // Need to break if the area height is smaller than the desired legend height
            if (lineID == this->areaHeight) { break; }
            this->labels_verRight.push_back(
                std::string(Config::axisLabels_padLeft_vr, Config::space)
                    .append(ansi_col)
                    .append(detail::trim2Size_ending(this->ds.m_data.at(colID).name, this->labels_verRightWidth))
                    .append(Config::term_setDefault));
            lineID++;
        }
        if (((this->areaHeight) - static_cast<long long>(this->dp.values_colIDs.size())) > 0) {
            for (; lineID < (static_cast<size_t>(this->areaHeight) - this->dp.values_colIDs.size()); ++lineID) {
                this->labels_verRight.push_back(
                    std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
            }
        }
        if ((static_cast<size_t>(this->areaHeight) >
             (Config::axisLabels_sizeMultipleForMultilegend_legend_vr * this->dp.values_colIDs.size()))) {

            for (size_t lineID_2 = 0; auto const &[ansi_col, colID] :
                                      std::views::zip((std::views::reverse(std::views::take(
                                                          this->dp.colScheme_fg_rawANSI, this->dp.values_colIDs.size()))),
                                                      std::views::reverse(this->dp.values_colIDs))) {
                this->labels_verRight.push_back(
                    std::string(Config::axisLabels_padLeft_vr, Config::space)
                        .append(ansi_col)
                        .append(detail::trim2Size_ending(this->ds.m_data.at(colID).name, this->labels_verRightWidth))
                        .append(Config::term_setDefault));
                lineID++;
                lineID_2++;
            }
        }

        for (; lineID < static_cast<size_t>(this->areaHeight); ++lineID) {
            this->labels_verRight.push_back(
                std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
        }
        // horBottom axis line
        this->labels_verRight.push_back(
            std::string(this->labels_verRightWidth + Config::axisLabels_padLeft_vr, Config::space));
    }

    // If there is just one category then the labels_verRight are empty strings (the series label is on axisName_vl)
    else {
        for (int i = 0; i < (this->areaHeight + 2); ++i) { this->labels_verRight.push_back(""); }
    }

    return ok();
}

Base::step_rt BarHS::compute_plot_area() {
    std::vector<double>              stackedSums(this->data_rowCount, 0.0);
    std::vector<std::vector<double>> doubleConverted{};

    auto ol = [&](auto const &valCol) {
        if constexpr (std::is_arithmetic_v<std::ranges::range_value_t<std::remove_cvref_t<decltype(valCol)>>>) {
            doubleConverted.push_back(std::vector<double>{});
            for (size_t i = 0; auto const &value : valCol) {
                stackedSums[i++] += value;
                doubleConverted.back().push_back(value);
            }
        }
        else { assert(false); }
    };
    for (auto const &valCol : this->values_data) { std::visit(ol, valCol); }

    auto const maxV          = std::ranges::max(stackedSums);
    auto const minV          = 0.0;
    auto const bigStepSize   = (maxV - minV) / (this->areaHeight - 0.125);
    auto const smallStepSize = bigStepSize / 8;

    this->plotArea = std::vector(static_cast<size_t>(this->areaHeight), std::string{});
    std::vector currentValColIDs(this->data_rowCount, 0uz);

    for (auto &resLine : std::views::reverse(this->plotArea)) {
        for (size_t resColID = 0; resColID < this->data_rowCount; ++resColID) {
            while (currentValColIDs[resColID] != doubleConverted.size() &&
                   doubleConverted[currentValColIDs[resColID]][resColID] < smallStepSize) {
                currentValColIDs[resColID]++;
            }

            // We exhausted this columm ... the rest is 'empty'
            if (currentValColIDs[resColID] == doubleConverted.size()) { resLine.push_back(Config::space); }

            // Full block of current color
            else if (doubleConverted[currentValColIDs[resColID]][resColID] >= bigStepSize) {
                resLine.append(this->dp.colScheme_fg_rawANSI.at(currentValColIDs[resColID]));
                resLine.append(Config::blocks_ver_str[8uz]);
                doubleConverted[currentValColIDs[resColID]][resColID] -= bigStepSize;
            }

            // Block of (possibly) mixed colours
            else {
                size_t const numOfSmallSteps =
                    static_cast<size_t>(doubleConverted[currentValColIDs[resColID]][resColID] / smallStepSize);

                resLine.append(this->dp.colScheme_fg_rawANSI.at(currentValColIDs[resColID]));
                doubleConverted[currentValColIDs[resColID]][resColID] -= numOfSmallSteps * smallStepSize;
                currentValColIDs[resColID]++;

                while (currentValColIDs[resColID] != doubleConverted.size() &&
                       doubleConverted[currentValColIDs[resColID]][resColID] < smallStepSize) {
                    currentValColIDs[resColID]++;
                }

                if (currentValColIDs[resColID] == doubleConverted.size()) {
                    resLine.append(Config::blocks_ver_str[numOfSmallSteps]);
                }
                else {
                    // Append the background color representing the next valCol
                    resLine.append(this->dp.colScheme_bg_rawANSI.at(currentValColIDs[resColID]));

                    // Subtract from the next valCol value of the remnant of this block
                    // Note_1: This is inaccurate as we may show the remnant bigger than it should be based on the data.
                    // Note_2: Regardless, this is the most reasonable way to make stacked bar chart work for all
                    // sensible cases
                    doubleConverted[currentValColIDs[resColID]][resColID] -= ((8uz - numOfSmallSteps) * smallStepSize);
                    resLine.append(Config::blocks_ver_str[numOfSmallSteps]);

                    // We meed to revert colors to default
                    resLine.append(Config::term_setDefault);
                }
            }
            resLine.push_back(Config::space);
        }
    }
    for (auto &resLine : this->plotArea) { resLine.pop_back(); }
    for (auto &resLine : this->plotArea) { resLine.append(Config::term_setDefault); }

    return ok();
}

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom
