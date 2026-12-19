#pragma once

#include <expected>
#include <functional>
#include <limits>
#include <optional>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <ankerl/unordered_dense.h>
#include <incplot-lib/datastore.hpp>
#include <incplot-lib/desired_plot.hpp>


namespace incom {
namespace terminal_plot {
namespace plot_structures {

using incerr_c             = incerr::incerr_code;
using guess_firstParamType = std::reference_wrapper<DesiredPlot>;
using guess_rt             = std::expected<guess_firstParamType, incerr_c>;

// Forward declarations
class Base;

namespace detail_ps {
struct _Eval;
} // namespace detail_ps

namespace eval {
template <typename PS>
requires(std::is_base_of_v<Base, PS>)
std::expected<DesiredPlot, incerr_c> evaluate_PS(DesiredPlot dp, DataStore const &ds);

template <typename... PSs>
requires(std::is_base_of_v<Base, PSs>, ...) && (sizeof...(PSs) > 0)
auto evaluate_PSs(DesiredPlot dp, DataStore const &ds);
} // namespace eval


// Classes derived from base represent 'plot structures' of particular types of plots (such as bar vertical, scatter
// etc.)
// Create a plot structure by deriving from Base or another plot structure and overriding the necessary steps.
class INCPLOT_LIB_API Base {
protected:
    // LEGACY WAY TO ACCESS DATA ... local views into the data held in DataStore

    // using vec_val_t =
    //     decltype(std::declval<DataStore::Column &>().get_filteredVariantData(std::vector<unsigned int>()));

    // std::optional<vec_val_t> labelTS_dataView = std::nullopt;
    // std::optional<vec_val_t> LOC_cat_dataView     = std::nullopt;
    // std::vector<vec_val_t>   LOC_values_dataViews;+

    DataStore const   &ds;
    DesiredPlot const &dp;

    // NEW WAY TO ACCESS DATA ... local copies of the data in question
    std::optional<DataStore::varCol_t> labelTS_data = std::nullopt;
    std::optional<DataStore::varCol_t> cat_data     = std::nullopt;
    std::vector<DataStore::varCol_t>   values_data;
    size_t                             data_rowCount = std::numeric_limits<size_t>::max();

public:
    // Descriptors - First thing to be computed.
    // BEWARE: The sizes here are 'as displayed' not the 'size in bytes' ... need to account for UTF8
    long long areaWidth = 0, areaHeight = 0;
    size_t    labels_verLeftWidth = 0, labels_verRightWidth = 0;


    size_t axis_verLeftSteps = 0, axis_varRightSteps = 0, axis_horTopSteps = 0, axis_horBottomSteps = 0;

    long long pad_left = Config::ps_padLeft, pad_right = Config::ps_padRight, pad_top = Config::ps_padTop,
              pad_bottom = Config::ps_padBottom;

    bool axisName_horTop_bool = false, axisName_horBottom_bool = false;

    bool axisName_verLeft_bool = false, axisName_verRight_bool = false;


    // Actual structure
    std::string              axisName_verLeft = "";
    std::vector<std::string> labels_verLeft;
    std::vector<std::string> axis_verLeft;

    std::vector<std::string> axis_verRight;
    std::vector<std::string> labels_verRight;
    std::string              axisName_verRight = "";

    std::string              axisName_horTop = "";
    std::vector<std::string> labels_horTop;
    std::string              axis_horTop;

    std::string              axis_horBottom;
    std::vector<std::string> labels_horBottom;
    std::string              axisName_horBottom = "";

    std::vector<std::string> corner_topLeft;
    std::vector<std::string> corner_bottomLeft;
    std::vector<std::string> corner_bottomRight;
    std::vector<std::string> corner_topRight;

    std::string areaCorner_tl = "";
    std::string areaCorner_bl = "";
    std::string areaCorner_br = "";
    std::string areaCorner_tr = "";

    std::vector<std::string> plotArea;

    std::vector<std::string> footer = {};

    // Compute size in bytes (for reserving the output str size), not size in 'displayed characters'
    size_t compute_lengthOfSelf() const;

public:
    using step_rt = std::expected<std::reference_wrapper<Base>, incerr_c>;

    Base() = delete;
    Base(DesiredPlot const &dp_ext, DataStore const &ds_ext) : ds(ds_ext), dp(dp_ext) {}
    virtual ~Base() = default;

    step_rt build_self() &;

    std::string build_plotAsString() const;

    ankerl::unordered_dense::set<uint32_t> compute_CPSinPS() const;

protected:
    Base(Base const &) = default;
    Base(Base &)       = default;
    Base(Base &&)      = default;

    step_rt ok() { return std::ref(*this); }

    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds)      = delete;
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds)     = delete;
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds)  = delete;
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds)      = delete;
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds) = delete;

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds) = delete;

protected:
    // TODO: Implement validate_descriptors for 'plot_structures'
    virtual step_rt validate_descriptors() { return ok(); }

    // Each step must be implemented by a derived class.
    virtual step_rt initialize_data_views() = 0;

    virtual step_rt compute_descriptors() = 0;

    virtual step_rt compute_axisName_vl() = 0;
    virtual step_rt compute_axisName_vr() = 0;

    virtual step_rt compute_labels_vl() = 0;
    virtual step_rt compute_labels_vr() = 0;

    virtual step_rt compute_axis_vl() = 0;
    virtual step_rt compute_axis_vr() = 0;

    virtual step_rt compute_axis_ht() = 0;
    virtual step_rt compute_axisName_ht() = 0;
    virtual step_rt compute_labels_ht() = 0;

    virtual step_rt compute_axis_hb() = 0;
    virtual step_rt compute_axisName_hb() = 0;
    virtual step_rt compute_labels_hb() = 0;

    virtual step_rt compute_corner_tl() = 0;
    virtual step_rt compute_corner_bl() = 0;
    virtual step_rt compute_corner_br() = 0;
    virtual step_rt compute_corner_tr() = 0;
    virtual step_rt compute_areaCorners() = 0;

    virtual step_rt compute_plot_area() = 0;

    virtual step_rt compute_footer() = 0;
};

class INCPLOT_LIB_API BarV : public Base {
    friend class Base;
    using Base::Base;

    friend struct detail_ps::_Eval;

protected:
    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt compute_filterFlags(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds);

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds);

protected:
    step_rt initialize_data_views() override;

    step_rt compute_descriptors() override;

    step_rt compute_axisName_vl() override;
    step_rt compute_axisName_vr() override;

    step_rt compute_labels_vl() override;
    step_rt compute_labels_vr() override;

    step_rt compute_axis_vl() override;
    step_rt compute_axis_vr() override;


    step_rt compute_corner_tl() override;
    step_rt compute_corner_bl() override;
    step_rt compute_corner_tr() override;
    step_rt compute_corner_br() override;
    step_rt compute_areaCorners() override;


    step_rt compute_axis_ht() override;
    step_rt compute_axisName_ht() override;
    step_rt compute_labels_ht() override;


    step_rt compute_axis_hb() override;
    step_rt compute_axisName_hb() override;
    step_rt compute_labels_hb() override;


    step_rt compute_plot_area() override;

    step_rt compute_footer() override;
};

class INCPLOT_LIB_API BarVM : public BarV {
    friend class Base;
    using BarV::BarV;

    friend struct detail_ps::_Eval;

protected:
    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds);

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds);

protected:
    step_rt compute_descriptors() override;

    step_rt compute_axisName_vl() override;

    step_rt compute_labels_vl() override;
    step_rt compute_labels_vr() override;

    step_rt compute_labels_hb() override;


    step_rt compute_plot_area() override;
};


class INCPLOT_LIB_API Scatter : public BarV {
    friend class Base;
    using BarV::BarV;

    friend struct detail_ps::_Eval;

protected:
    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds);

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds);

protected:
    step_rt compute_axisName_vl() override;
    step_rt compute_labels_vl() override;

    // labels_vr are actually the legend here
    step_rt compute_labels_vr() override;
    step_rt compute_axis_vr() override;


    step_rt compute_axis_ht() override;


    step_rt compute_axisName_hb() override;
    step_rt compute_labels_hb() override;


    step_rt compute_plot_area() override;
};

class INCPLOT_LIB_API Multiline : public Scatter {
    friend class Base;
    using Scatter::Scatter;

    friend struct detail_ps::_Eval;

protected:
    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds);

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds);

protected:
    step_rt compute_axis_vr() override;

    step_rt compute_axis_ht() override;

    step_rt compute_plot_area() override;
};

class INCPLOT_LIB_API BarHM : public Multiline {
    friend class Base;
    using Multiline::Multiline;

    friend struct detail_ps::_Eval;

protected:
    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds);

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds);

protected:
    step_rt compute_descriptors() override;

    step_rt compute_axis_hb() override;
    step_rt compute_labels_vr() override;
    step_rt compute_labels_hb() override;

    step_rt compute_plot_area() override;
};

class INCPLOT_LIB_API BarHS : public BarHM {
    friend class Base;
    using BarHM::BarHM;

    friend struct detail_ps::_Eval;

protected:
    static guess_rt guess_TSCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_catCol(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_valueCols(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_sizes(guess_firstParamType &&dp_pr, DataStore const &ds);
    static guess_rt guess_TFfeatures(guess_firstParamType &&dp_pr, DataStore const &ds);

    static std::pair<incom::terminal_plot::DesiredPlot, size_t> compute_priorityFactor(
        incom::terminal_plot::DesiredPlot &&dp_pr, DataStore const &ds);

protected:
    step_rt compute_labels_vl() override;
    step_rt compute_labels_vr() override;

    step_rt compute_plot_area() override;
};

} // namespace plot_structures
} // namespace terminal_plot
} // namespace incom