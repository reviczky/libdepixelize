#include "../kopftracer2011.h"
#include <glibmm/init.h>
#include <gdkmm/wrap_init.h>
#include <iostream>
#include "priv/2geom/svg-path-render.h"
#include "render-svg.h"

using namespace std;

void print_help(int argc, char *argv[])
{
    cerr << "How to use:\n"
        " " << argv[0] << " OPTIONS"
         << endl;
}

int main(int argc, char *argv[])
{
    Glib::init();
    Gdk::wrap_init();

    if (argc == 2) {
        try {
            print_svg(cout, Tracer::Kopf2011::to_splines(string(argv[1])));
        } catch (const Gdk::PixbufError &e) {
            cerr << "Problem while processing file:\n"
                 << e.what().raw() << endl;
        } catch (const Glib::FileError &e) {
            cerr << "Problem while accessing file:\n"
                 << e.what().raw() << endl;
        }
    } else {
        print_help(argc, argv);
    }

    return 0;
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
