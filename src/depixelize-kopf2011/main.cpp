#include "../kopftracer2011.h"
#include <glibmm/init.h>
#include <gdkmm/wrap_init.h>
#include <iostream>
#include "priv/2geom/svg-path-render.h"
#include "render-svg.h"
#include <popt.h>
#include <fstream>
#include <cstdio>
#include <cstdlib>

using namespace std;

namespace {

const char *output;

poptOption options[] = {
    {"output", 'o',
     POPT_ARG_STRING, &output, 0,
     "Export document to a SVG file",
     "FILENAME"},
    POPT_AUTOHELP
    POPT_TABLEEND
};

} // anonymous namespace

int main(int argc, char const *argv[])
{
    Glib::init();
    Gdk::wrap_init();

    poptContext popt_con = poptGetContext(NULL, argc, argv, options, 0);
    poptGetNextOpt(popt_con);
    char const *input = poptGetArg(popt_con);

    if ( !input ) {
        poptPrintUsage(popt_con, stderr, 0);
        return EXIT_FAILURE;
    }

    try {
        Tracer::Splines splines = Tracer::Kopf2011::to_splines(string(input));

        if ( output ) {
            ofstream out(output);
            print_svg(out, splines);
        } else {
            print_svg(cout, splines);
        }
    } catch (const Gdk::PixbufError &e) {
        cerr << "Problem while processing file:\n"
             << e.what().raw() << endl;
        return EXIT_FAILURE;
    } catch (const Glib::FileError &e) {
        cerr << "Problem while accessing file:\n"
             << e.what().raw() << endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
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
