
#include <gtest/gtest.h>
#include <incstd/incstd_all.hpp>

#include <incplot-lib.hpp>
#include <tests_config.hpp>

using namespace incom::terminal_plot::testing;

TEST(BarHM, short_utf8_labels) {
    incplot::DesiredPlot::DP_CtorStruct opts{
        .tar_width = 100,
        .plot_type_name = std::type_index(typeid(incplot::plot_structures::BarHM)),
        .lts_colName = "label",
        .v_colNames = {"pints", "bottles"},
    };
    auto plot = incplot::make_plot(opts, R"({"label":"AÉ","pints":30,"bottles":14}
{"label":"BØ","pints":12,"bottles":22}
{"label":"CÅ","pints":21,"bottles":16}
)");
    ASSERT_TRUE(plot.has_value());
    EXPECT_NE(plot->find("É"), std::string::npos);
    EXPECT_NE(plot->find("Ø"), std::string::npos);
    EXPECT_NE(plot->find("Å"), std::string::npos);
}