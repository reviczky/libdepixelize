// SPDX-License-Identifier: LGPL-2.1-or-later OR GPL-2.0-or-later

#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>

#include <glibmm/init.h>
#include <glibmm/fileutils.h>
#include <gdkmm/wrap_init.h>
#include <gdkmm/pixbuf.h>
#include <popt.h>

#include "depixelize/depixelize.h"

namespace {

enum Output : int
{
    VORONOI = 1,
    GROUPED_VORONOI,
    NON_SMOOTH,
    SMOOTH
};

const char *output;
Depixelize::Options opts;
int output_type = SMOOTH;
int show_version = 0;

poptOption options[] = {
    {"output", 'o',
     POPT_ARG_STRING, &output, 0,
     "Export document to a SVG file",
     "FILENAME"},
    {"curves", 'c',
     POPT_ARG_DOUBLE, &opts.curves_multiplier, 0,
     "Favors connections that are part of a long curve",
     "MULTIPLIER"},
    {"islands", 'i',
     POPT_ARG_INT, &opts.islands_weight, 0,
     "Avoid single disconnected pixels",
     "WEIGHT"},
    {"sparse-pixels", 'm',
     POPT_ARG_DOUBLE, &opts.sparse_pixels_multiplier, 0,
     "Favors connections that are part of foreground color",
     "MULTIPLIER"},
    {"sparse-pixels-radius", 'r',
     POPT_ARG_INT, &opts.sparse_pixels_radius, 0,
     "Favors connections that are part of foreground color",
     "WINDOW-RADIUS"},
    {"voronoi", 'v',
     POPT_ARG_VAL, &output_type, VORONOI,
     "Output composed of straight lines",
     nullptr},
    {"grouped-voronoi", 'g',
     POPT_ARG_VAL, &output_type, GROUPED_VORONOI,
     "Output composed of straight lines (grouping neighbours cells sharing the same color)",
     nullptr},
    {"no-smooth", 'n',
     POPT_ARG_VAL, &output_type, NON_SMOOTH,
     "Preserve staircasing artifacts",
     nullptr},
    {"version", '\0',
     POPT_ARG_NONE, &show_version, 0,
     "Displays version and exit",
     nullptr},
    POPT_AUTOHELP
    POPT_TABLEEND
};

void print_svg(std::ostream &svg, const Depixelize::Splines &splines)
{
    svg << std::setprecision(std::numeric_limits<Geom::Coord>::digits10)
        << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\""
        << splines.width() << "px\" height=\"" << splines.height() << "px\">\n";

    for (auto const &it : splines) {
        svg << "\t<path d=\""
            << it.pathVector
            << std::hex
            << "\" fill=\"#"
            << std::setfill('0')
            << std::setw(2) << int(it.rgba[0])
            << std::setw(2) << int(it.rgba[1])
            << std::setw(2) << int(it.rgba[2])
            << std::setw(0) << std::setfill(' ') << "\" fill-opacity=\""
            << double(it.rgba[3]) / 255
            << std::dec
            << "\" />\n";
    }

    svg << "</svg>" << std::endl;
}

} // namespace

int main(int argc, char const *argv[])
{
    Glib::init();
    Gdk::wrap_init();

    auto popt_con = poptGetContext(argv[0], argc, argv, options, 0);
    poptGetNextOpt(popt_con);
    auto input = poptGetArg(popt_con);
    opts.optimize = output_type == SMOOTH;

    if (show_version) {
        std::cout << "0.1" << std::endl;
        poptFreeContext(popt_con);
        return EXIT_SUCCESS;
    }

    if (!input) {
        poptPrintUsage(popt_con, stderr, 0);
        poptFreeContext(popt_con);
        return EXIT_FAILURE;
    }

    if (opts.sparse_pixels_radius < 1) {
        std::cerr << "Sparse pixels radius (-r) should be a positive number" << std::endl;
        poptFreeContext(popt_con);
        return EXIT_FAILURE;
    }

    if (opts.sparse_pixels_radius == 1) {
        std::cerr << "WARNING: Using value of 1 for sparse pixels radius (-r) doesn't make sense" << std::endl;
    }

    try {
        auto const pixbuf = Gdk::Pixbuf::create_from_file(input);

        Depixelize::Splines splines;
        switch (output_type) {
            case VORONOI:
                splines = Depixelize::to_voronoi(pixbuf, opts);
                break;
            case GROUPED_VORONOI:
                splines = Depixelize::to_grouped_voronoi(pixbuf, opts);
                break;
            default:
                splines = Depixelize::to_splines(pixbuf, opts);
                break;
        }

        if (output) {
            std::ofstream out(output);
            print_svg(out, splines);
        } else {
            print_svg(std::cout, splines);
        }
    } catch (const Gdk::PixbufError &e) {
        std::cerr << "Problem while processing file:\n"
             << e.what()
             << std::endl;
        poptFreeContext(popt_con);
        return EXIT_FAILURE;
    } catch (const Glib::FileError &e) {
        std::cerr << "Problem while accessing file:\n"
             << e.what()
             << std::endl;
        poptFreeContext(popt_con);
        return EXIT_FAILURE;
    }

    // Could be freed before, but variable is still accessible...
    poptFreeContext(popt_con);
}

/*
  Local Variables:
  mode:c++
  c-file-style:"stroustrup"
  c-file-offsets:((innamespace . 0)(inline-open . 0)(case-label . +))
  indent-tabs-mode:nil
  fill-column:99
  End:
*/
// vim: filetype=cpp:expandtab:shiftwidth=4:tabstop=8:softtabstop=4:encoding=utf-8:textwidth=99 :
