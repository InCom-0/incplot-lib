#include <algorithm>
#include <cstdint>
#include <functional>
#include <ranges>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>

#include <incplot-lib.hpp>
#include <incplot-lib_private/detail.hpp>
#include <incplot-lib_private/plot_eval_impl.hpp>
#include <incstd/console/ansi2html.hpp>
#include <incstd/core/variant_utils.hpp>

#include <magic_enum/magic_enum.hpp>


namespace incom {
namespace terminal_plot {

using incerr_c = incerr::incerr_code;
using enum Unexp_plotDrawer;


namespace detail {
auto _get_vpt_mpNames2Types(DesiredPlot const &dp, DataStore const &ds) {
    return std::invoke(
        [&]<size_t... IDXs>(std::index_sequence<IDXs...>) {
            return incom::standard::variant_utils::VariantUtility<
                std::variant_alternative_t<IDXs, var_plotTypes>...>::gen_alternsMap(dp, ds);
        },
        std::make_index_sequence<std::variant_size_v<var_plotTypes>>());
}
} // namespace detail


// IMLEMENTATION OF MAIN SIMPLIFIED INTERFACE OF THE LIBRARY
// Making the plot
// IE: 1) evaluate possibilities, 2) build plotStructure, 3) render into a final string (or render error message)
std::expected<std::string, incerr_c> make_plot(DesiredPlot &&dp_ctrs, std::string_view inputData) {
    using namespace incom::terminal_plot;
    auto ds = parsers::Parser::parse(inputData);
    if (not ds.has_value()) { return std::unexpected(ds.error()); }

    auto lam_buildPAS = [&](auto &&ps_var) {
        auto visi = [&](auto &&ps) -> std::expected<std::string, incerr_c> {
            // HTML mode:
            // 1) Create AnsiToHtml converter
            // 2) Build normal output as if outputting ANSI sequences
            // 3) Convert that output into HTML
            bool const canvas_mode = dp_ctrs.htmlModeCanvas_bool.has_value() && dp_ctrs.htmlModeCanvas_bool.value();
            bool const html_mode   = dp_ctrs.htmlMode_bool.has_value() && dp_ctrs.htmlMode_bool.value();
            if (canvas_mode || html_mode) {
                auto rs = dp_ctrs.create_minifiedFonts_woff2Base64_bestEffort(ps.compute_CPSinPS());

                if (not rs.has_value()) { return std::unexpected(rs.error()); }
                if (not rs->second.empty()) {
                    dp_ctrs.additionalInfo.push_back(
                        std::string("The following codepoints weren't found in any of the provided fonts:\n"sv));
                    // Exchange the below for the std::format version (commented below once on GCC 15 everywhere)
                    std::string concat;
                    for (uint32_t const &oneCP : rs->second) {
                        concat.append(std::to_string(oneCP));
                        concat.push_back(',');
                        concat.push_back(' ');
                    }
                    concat.pop_back();
                    concat.pop_back();
                    dp_ctrs.additionalInfo.push_back(std::move(concat));
                    // dp_ctrs.additionalInfo.push_back(std::format("{:n}\n", rs->second));
                }

                auto vi = std::views::transform(rs->first, [](auto const &oneFont) {
                    return AnsiToHtml::Options::FontFace{
                        .sources = {AnsiToHtml::Options::FontFaceSource::embedded(oneFont)}};
                });

                auto ath_converter = incstd::console::AnsiToHtml(
                    AnsiToHtml::Options{.font_faces = std::vector<AnsiToHtml::Options::FontFace>{vi.begin(), vi.end()},
                                        .schm       = incstd::console::color_schemes::conv_s16s256(dp_ctrs.colScheme),
                                        .schm_backgroundOverride = dp_ctrs.colScheme_HTMLbackgroundOverride},
                    std::string{incplot::Config::default_minifiedFontName});

                std::string const ansiRes = ps.build_plotAsString();
                if (canvas_mode) {
                    // TODO: Change placehodler implementation same as non canvas ... to valid canvas implementation
                    return ath_converter.convert(std::string_view(ansiRes.begin() + 1, ansiRes.end() - 1));
                }
                else { return ath_converter.convert(std::string_view(ansiRes.begin() + 1, ansiRes.end() - 1)); }
            }

            // Classic mode:
            else { return ps.build_plotAsString(); }
            std::unreachable();
        };

        return std::visit(visi, ps_var);
    };

    // 1) If dp plot_type_name is set then: a) evaluate that one, if not b) evaluate all and then reduce to the most
    // likely
    // 2) Build the right plot_structure inside a variant
    // 3) Generate plotAsString from the plot_structure variant created in step 2
    if (dp_ctrs.plot_type_name.has_value()) {
        return evaluate_onePSpossibility(dp_ctrs, ds.value())
            .and_then(std::bind_back(build_plotStructure, ds.value()))
            .and_then(lam_buildPAS);
    }
    else {
        return evaluate_allPSpossibilities(dp_ctrs, ds.value())
            .and_then(std::bind_back(build_plotStructure, ds.value()))
            .and_then(lam_buildPAS);
    }
    std::unreachable();
}

std::string make_plot_collapseUnExp(DesiredPlot &&dp_ctrs, std::string_view inputData) {
    auto res = make_plot(std::forward<decltype(dp_ctrs)>(dp_ctrs), inputData);
    if (res.has_value()) { return res.value(); }

    const auto &error  = res.error();
    std::string result = std::string("Error encountered.\nError category is: ")
                             .append(error.category().name())
                             .append("\nError name is: ")
                             .append(error.message());

    if (not error.get_customMessage().empty()) {
        result.append("\n\nAdditional context:\n");
        result.append(error.get_customMessage());
    }
    return result;
}

// Building plot structure (ie. all the different parts of the plot individually)
std::expected<var_plotTypes, incerr_c> build_plotStructure(DesiredPlot const &dp, DataStore const &ds) {
    if (not dp.plot_type_name.has_value()) { return std::unexpected(incerr_c::make(BPS_dpIsNullopt)); }

    // This is a map of constructed 'plot_structures' inside an std::variant
    // This strange incantation create a lambda with 'index_sequence' and immediatelly invokes it to generate the
    // variantTypeMap with the right types inside it based on var_plotTypes defined elsewhere
    auto const mp_names2Types = detail::_get_vpt_mpNames2Types(dp, ds);
    auto       varCpy         = mp_names2Types.at(dp.plot_type_name.value());

    // Check if what is specified in dp 'plot_type_name' is one of the types in var_plotTypes
    if (auto const &found = mp_names2Types.find(dp.plot_type_name.value()); found == mp_names2Types.end()) {
        return std::unexpected(incerr_c::make(BPS_typeIndexInDPisNotIn_var_plotTypes));
    }
    else {
        auto ol = [&](auto &var) -> std::expected<var_plotTypes, incerr_c> {
            if (auto result = var.build_self(); not result) { return std::unexpected(result.error()); }
            return var_plotTypes(std::move(var));
        };
        auto varCpy = found->second;
        return std::visit(ol, varCpy);
    }
};

// Desired plot possibilities evaluations
std::expected<DesiredPlot, incerr_c> evaluate_onePSpossibility(DesiredPlot const &dp, DataStore const &ds) {
    // Cannot evaluate what isn't specified in dp 'plot_type_name'
    if (not dp.plot_type_name.has_value()) { return std::unexpected(incerr_c::make(EVAPS_dpIsNullopt)); }

    auto const mp_names2Types = detail::_get_vpt_mpNames2Types(dp, ds);

    // Check if what is specified in dp 'plot_type_name' is one of the types in var_plotTypes
    if (auto const &found = mp_names2Types.find(dp.plot_type_name.value()); found == mp_names2Types.end()) {
        return std::unexpected(incerr_c::make(EVAPS_typeIndexInDPisNotIn_var_plotTypes));
    }
    else {
        auto ol = [&](auto &var) -> std::expected<DesiredPlot, incerr_c> {
            return plot_structures::eval::evaluate_PS<std::remove_cvref_t<decltype(var)>>(dp, ds);
        };

        auto varCpy = found->second;
        return std::visit(ol, varCpy);
    }
}

std::expected<DesiredPlot, incerr_c> evaluate_allPSpossibilities(DesiredPlot const &dp, DataStore const &ds) {

    auto lam_reducePossibilitiesToOne = [](auto &&vec_possibilities) -> std::expected<DesiredPlot, incerr_c> {
        auto fv  = std::views::filter(vec_possibilities, [](auto const &item) { return item.second.has_value(); });
        auto res = std::ranges::max_element(
            fv, [](auto const &lhs, auto const &rhs) { return lhs.second.value().second < rhs.second.value().second; });

        if (res == fv.end()) {
            return std::unexpected(
                incerr_c::make(EVAPS_impossibleToDrawAnyPlot,
                               "Incplot tried to guess suitable plot type, but no plot type was evaluated as drawable "
                               "in the current settings/environment.\n"
                               "The most common cause of this error is specifying incompatible plot sizing."sv));
        }
        else { return res->second.value().first; }
    };

    return lam_reducePossibilitiesToOne(std::invoke(
        [&]<typename T, T... ints>(std::integer_sequence<T, ints...>) {
            return plot_structures::eval::evaluate_PSs<std::variant_alternative_t<ints, var_plotTypes>...>(dp, ds);
        },
        std::make_index_sequence<std::variant_size_v<var_plotTypes>>()));
}

} // namespace terminal_plot
} // namespace incom