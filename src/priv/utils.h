/*  This file is part of the libdepixelize project
    Copyright (C) 2013 Vinícius dos Santos Oliveira <vini.ipsmaker@gmail.com>

    GNU Lesser General Public License Usage
    This library is free software; you can redistribute it and/or modify it
    under the terms of the GNU Lesser General Public License as published by the
    Free Software Foundation; either version 2.1 of the License, or (at your
    option) any later version.
    You should have received a copy of the GNU Lesser General Public License
    along with this library.  If not, see <http://www.gnu.org/licenses/>.

    GNU General Public License Usage
    Alternatively, this library may be used under the terms of the GNU General
    Public License as published by the Free Software Foundation, either version
    2 of the License, or (at your option) any later version.
    You should have received a copy of the GNU General Public License along with
    this library.  If not, see <http://www.gnu.org/licenses/>.

    This library is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
    Lesser General Public License for more details.
*/

#ifndef LIBDEPIXELIZE_TRACER_UTILS_H
#define LIBDEPIXELIZE_TRACER_UTILS_H

#include "pixelgraph.h"
#include "simplifiedvoronoi.h"
#include <iostream>
#include <ios>
#include <iomanip>

namespace Tracer {
namespace Utils {

inline void print_svg(std::ostream &svg, PixelGraph &graph)
{
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\""
        " width=\"" << graph.width() * 9 + 1
        << "px\" height=\"" << graph.height() * 9 + 1
        << "px\">";

    // Background: The pixels
    for ( int i = 0 ; i != graph.width() ; ++i ) {
        for ( int j = 0 ; j != graph.height() ; ++j ) {
            PixelGraph::Node *it = &graph[i][j];
            svg << "<circle cx=\"" << i * 9 + 5
                << "\" cy=\"" << j * 9 + 5;
            std::hex(svg);
            svg << "\" r=\"4\" fill=\"#"
                << std::setfill('0')
                << std::setw(2) << int(it->rgba[0])
                << std::setw(2) << int(it->rgba[1])
                << std::setw(2) << int(it->rgba[2])
                << std::setw(0) << std::setfill(' ') << "\" fill-opacity=\""
                << double(it->rgba[3]) / 255.
                <<  "\"/>";
            std::dec(svg);
        }
    }

    // Foreground: The edges
    for ( int i = 0 ; i != graph.width() ; ++i ) {
        for ( int j = 0 ; j != graph.height() ; ++j ) {
            PixelGraph::Node *it = &graph[i][j];

            // The code following may point to non-existent objects, but that's
            // okay, because we never dereference these objects

            // Only 4 from the 8 directions are accessed, because the graph
            // contains references in the two-directions

            // s
            if (it->adj.count(it + graph.width())) {
                svg << "<line x1=\"" << i * 9 + 5 << "\" y1=\"" << j * 9 + 5
                    << "\" x2=\"" << i * 9 + 5 << "\" y2=\"" << (j + 1) * 9 + 5
                    << "\" stroke=\"black\"/>";
            }

            // e
            if (it->adj.count(it + 1)) {
                svg << "<line x1=\"" << i * 9 + 5 << "\" y1=\"" << j * 9 + 5
                    << "\" x2=\"" << (i + 1) * 9 + 5 << "\" y2=\"" << j * 9 + 5
                    << "\" stroke=\"black\"/>";
            }

            // se
            if (it->adj.count(it + graph.width() + 1)) {
                svg << "<line x1=\"" << i * 9 + 5 << "\" y1=\"" << j * 9 + 5
                    << "\" x2=\"" << (i + 1) * 9 + 5
                    << "\" y2=\"" << (j + 1) * 9 + 5
                    << "\" stroke=\"black\"/>";
            }

            // sw
            if (it->adj.count(it + graph.width() - 1)) {
                svg << "<line x1=\"" << i * 9 + 5 << "\" y1=\"" << j * 9 + 5
                    << "\" x2=\"" << (i - 1) * 9 + 5
                    << "\" y2=\"" << (j + 1) * 9 + 5
                    << "\" stroke=\"black\"/>";
            }
        }
    }
    

    svg << "</svg>" << std::endl;
}

template<class T>
void print_svg(std::ostream &svg, const SimplifiedVoronoi<T> &diagram)
{
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\""
        " width=\"" << diagram.width()
        << "px\" height=\"" << diagram.height()
        << "px\">";

    for ( typename SimplifiedVoronoi<T>::const_iterator it = diagram.begin()
              , end = diagram.end() ; it != end ; ++it ) {
        typename std::vector< Point<T> >::const_iterator
            it2 = it->vertices.begin(), end2 = it->vertices.end();
        if ( it2 == end2 )
            continue;

        svg << "<path d=\"M";

        for ( ; it2 != end2 ; ++it2 )
            svg << ' ' << it2->x << ' ' << it2->y;

        std::hex(svg);
        svg << " z\" fill=\"#"
            << std::setfill('0')
            << std::setw(2) << int(it->rgba[0])
            << std::setw(2) << int(it->rgba[1])
            << std::setw(2) << int(it->rgba[2])
            << std::setw(0) << std::setfill(' ') << "\" fill-opacity=\""
            << double(it->rgba[3]) / 255.;
        std::dec(svg);

        svg << "\" />";
    }

    svg << "</svg>" << std::endl;
}

template<class T>
void print_svg(std::ostream &svg, const Splines<T> &splines,
               int width, int height,
               bool smooth = false)
{
    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\""
        " width=\"" << width
        << "px\" height=\"" << height
        << "px\">";

    for ( typename Splines<T>::const_iterator it = splines.begin(),
              end = splines.end() ; it != end ; ++it ) {
        typename std::vector< Point<T> >::const_iterator
            it2 = it->vertices.begin(), end2 = it->vertices.end();
        if ( it2 == end2 )
            continue;

        svg << "<path d=\"M";

        if ( smooth ) {
            Point<T> last = it->vertices.back();

            {
                Point<T> middle = (last + *it2) / 2;

                svg << ' ' << middle.x << ',' << middle.y;

                svg << (it2->smooth ? " Q" : " L");

                svg << ' ' << it2->x << ',' << it2->y;

                last = *it2;
                ++it2;
            }

            for ( ; it2 != end2 ; ++it2 ) {
                Point<T> middle = (last + *it2) / 2;

                if ( !last.smooth )
                    svg << " L";

                svg << ' ' << middle.x << ',' << middle.y;

                svg << (it2->smooth ? " Q" : " L");

                svg << ' ' << it2->x << ',' << it2->y;

                last = *it2;
            }

            if ( !last.smooth )
                svg << " L";

            {
                Point<T> middle = (last + it->vertices.front()) / 2;
                svg << ' ' << middle.x << ',' << middle.y;
            }
        } else {
            for ( ; it2 != end2 ; ++it2 )
                svg << ' ' << it2->x << ',' << it2->y;
        }

        for ( typename std::vector< std::vector< Point<T> > >::const_iterator
                  it3 = it->holes.begin(), end3 = it->holes.end() ; it3 != end3
                  ; ++it3 ) {
            svg << " M";

            it2 = it3->begin();
            end2 = it3->end();

            if ( smooth ) {
                Point<T> last = it3->back();

                {
                    Point<T> middle = (last + *it2) / 2;

                    svg << ' ' << middle.x << ',' << middle.y;

                    svg << (it2->smooth ? " Q" : " L");

                    svg << ' ' << it2->x << ',' << it2->y;

                    last = *it2;
                    ++it2;
                }

                for ( ; it2 != end2 ; ++it2 ) {
                    Point<T> middle = (last + *it2) / 2;

                    if ( !last.smooth )
                        svg << " L";

                    svg << ' ' << middle.x << ',' << middle.y;

                    svg << (it2->smooth ? " Q" : " L");

                    svg << ' ' << it2->x << ',' << it2->y;

                    last = *it2;
                }

                if ( !last.smooth )
                    svg << " L";

                {
                    Point<T> middle = (last + it3->front()) / 2;
                    svg << ' ' << middle.x << ',' << middle.y;
                }
            } else {
                for ( ; it2 != end2 ; ++it2 )
                    svg << ' ' << it2->x << ',' << it2->y;
            }
        }

        std::hex(svg);
        svg << "\" fill=\"#"
            << std::setfill('0')
            << std::setw(2) << int(it->rgba[0])
            << std::setw(2) << int(it->rgba[1])
            << std::setw(2) << int(it->rgba[2])
            << std::setw(0) << std::setfill(' ') << "\" fill-opacity=\""
            << double(it->rgba[3]) / 255.;
        std::dec(svg);

        svg << "\" />";
    }

    svg << "</svg>" << std::endl;
}

} // namespace Utils
} // namespace Tracer

#endif // LIBDEPIXELIZE_TRACER_UTILS_H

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
