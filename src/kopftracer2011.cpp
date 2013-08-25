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

#include <utility>
#include <algorithm>
#include "kopftracer2011.h"
#include "priv/yuv.h"
#include "priv/splines.h"

#define TODO_REMOVEME 1
#ifdef TODO_REMOVEME
#include <iostream>
#include <fstream>
#include "priv/utils.h"

std::ostream &operator<<(std::ostream &out, const Tracer::PixelGraph::Node &v)
{
    out << "RGBA(" << int(v.rgba[0]) << ',' << int(v.rgba[1]) << ','
        << int(v.rgba[2]) << ',' << int(v.rgba[3]) << ')';
    return out;
}
#endif

namespace Tracer {
namespace Heuristics {

int curves(PixelGraph &graph, PixelGraph::Node *a, PixelGraph::Node *b);
bool islands(PixelGraph &graph, PixelGraph::Node *a, PixelGraph::Node *b);

struct SparsePixels
{
    typedef std::pair<PixelGraph::Node*, PixelGraph::Node*> Edge;
    typedef std::pair<Edge, int> EdgeWeight;

    void operator()(PixelGraph &graph, int radius);

    static bool similar_colors(PixelGraph::Node *n, Edge edge);

    EdgeWeight diagonals[2];
};

} // namespace Heuristics

Kopf2011::Kopf2011(const std::string &filename,
                   const HeuristicsOptions &heuristicsOptions)
{
    Glib::RefPtr<Gdk::Pixbuf> buf = Gdk::Pixbuf::create_from_file(filename);
    PixelGraph graph(buf);

    if ( !graph.width() || !graph.height() )
        return;

#ifndef NDEBUG
    graph.checkConsistency();
#endif

    // This step could be part of the initialization of PixelGraph
    // and decrease the necessary number of passes
    graph.connectAllNeighbors();

#ifndef NDEBUG
    graph.checkConsistency();
#endif

    // This step can't be part of PixelGraph initilization without adding some
    // cache misses due to random access patterns that might be injected
    _disconnect_neighbors_with_dissimilar_colors(graph);

#ifndef NDEBUG
    graph.checkConsistency();
#endif

    // This and below steps must be executed in separate.
    // Otherwise, there will be colateral effects due to misassumption about the
    // data being read.
    _remove_crossing_edges_safe(graph);

#ifndef NDEBUG
    graph.checkConsistency();
#endif

    _remove_crossing_edges_unsafe(graph, heuristicsOptions);

#ifndef NDEBUG
    graph.checkConsistency();
#endif

    SimplifiedVoronoi<double> voronoi(graph);
    //std::ofstream svg("test.svg");
    //Utils::print_svg(svg, voronoi);

    Splines<double> splines(voronoi);

    std::ofstream svg("test.svg");
    Utils::print_svg(svg, splines, voronoi.width(), voronoi.height(), true);
}

// TODO: move this function (plus connectAllNeighbors) to PixelGraph constructor
inline void
Kopf2011::_disconnect_neighbors_with_dissimilar_colors(PixelGraph &graph)
{
    using colorspace::similar_colors;
    for ( PixelGraph::iterator it = graph.begin(), end = graph.end() ; it != end
              ; ++it ) {
        if ( it->adj.top )
            it->adj.top = similar_colors(it->rgba, (it - graph.width())->rgba);
        if ( it->adj.topright ) {
            it->adj.topright
                = similar_colors(it->rgba, (it - graph.width() + 1)->rgba);
        }
        if ( it->adj.right )
            it->adj.right = similar_colors(it->rgba, (it + 1)->rgba);
        if ( it->adj.bottomright ) {
            it->adj.bottomright
                = similar_colors(it->rgba, (it + graph.width() + 1)->rgba);
        }
        if ( it->adj.bottom ) {
            it->adj.bottom
                = similar_colors(it->rgba, (it + graph.width())->rgba);
        }
        if ( it->adj.bottomleft ) {
            it->adj.bottomleft
                = similar_colors(it->rgba, (it + graph.width() - 1)->rgba);
        }
        if ( it->adj.left )
            it->adj.left = similar_colors(it->rgba, (it - 1)->rgba);
        if ( it->adj.topleft ) {
            it->adj.topleft = similar_colors(it->rgba,
                                             (it - graph.width() - 1)->rgba);
        }
    }
}

/**
 * This method removes crossing edges if the 2x2 block is fully connected.
 *
 * In this case the two diagonal connections can be safely removed without
 * affecting the final result.
 *
 * \TODO: It should remember/cache who are the unsafe crossing edges?
 */
inline void Kopf2011::_remove_crossing_edges_safe(PixelGraph &graph)
{
    if ( graph.width() < 2 || graph.height() < 2 )
        return;

    PixelGraph::iterator it = graph.begin();
    for ( int i = 0 ; i != graph.height() - 1 ; ++i, ++it ) {
        for ( int j = 0 ; j != graph.width() - 1 ; ++j, ++it ) {
            // this <-> right
            if ( !it->adj.right )
                continue;

            // this <-> down
            if ( !it->adj.bottom )
                continue;

            PixelGraph::iterator down_right = it + graph.width() + 1;

            // down_right <-> right
            if ( !down_right->adj.top )
                continue;

            // down_right <-> down
            if ( !down_right->adj.left )
                continue;

            // main diagonal
            // this <-> down_right
            it->adj.bottomright = 0;
            down_right->adj.topleft = 0;

            // secondary diagonal
            // right <-> down
            (it + 1)->adj.bottomleft = 0;
            (it + graph.width())->adj.topright = 0;
        }
    }
}

/**
 * This method removes crossing edges using the heuristics.
 */
inline void Kopf2011::_remove_crossing_edges_unsafe(
    PixelGraph &graph, const HeuristicsOptions &heuristicsOptions)
{
    if ( graph.width() < 2 || graph.height() < 2 )
        return;

    // Iterate over the graph, 2x2 blocks at time
    PixelGraph::iterator it = graph.begin();
    for (int i = 0 ; i != graph.height() - 1 ; ++i, ++it ) {
        for ( int j = 0 ; j != graph.width() - 1 ; ++j, ++it ) {
            using std::pair;
            using std::make_pair;

            typedef pair<PixelGraph::Node*, PixelGraph::Node*> Edge;
            typedef pair<Edge, int> EdgeWeight;

            EdgeWeight diagonals[2] = {
                make_pair(make_pair(&*it, &*(it + graph.width() + 1)), 0),
                make_pair(make_pair(&*(it + 1), &*(it + graph.width())), 0)
            };

            // Check if there are crossing edges
            if ( !diagonals[0].first.first->adj.bottomright
                 || !diagonals[1].first.first->adj.bottomleft ) {
                continue;
            }

            // Compute weights
            for ( int i = 0 ; i != 2 ; ++i ) {
                // Curves and islands heuristics
                PixelGraph::Node *a = diagonals[i].first.first;
                PixelGraph::Node *b = diagonals[i].first.second;

                diagonals[i].second += Heuristics::curves(graph, a, b)
                    * heuristicsOptions.curvesMultiplier;

                diagonals[i].second += Heuristics::islands(graph, a, b)
                    * heuristicsOptions.islandsWeight;
            }

            {
                // Sparse pixels heuristic
                Heuristics::SparsePixels sparse_pixels;

                for ( int i = 0 ; i != 2 ; ++i )
                    sparse_pixels.diagonals[i] = diagonals[i];

                sparse_pixels(graph, heuristicsOptions.sparsePixelsRadius);

                for ( int i = 0 ; i != 2 ; ++i ) {
                    diagonals[i].second += sparse_pixels.diagonals[i].second
                        * heuristicsOptions.sparsePixelsMultiplier;
                }
            }

            // Remove edges with lower weight
            if ( diagonals[0].second > diagonals[1].second ) {
                diagonals[1].first.first->adj.bottomleft = 0;
                diagonals[1].first.second->adj.topright = 0;
            } else if ( diagonals[0].second < diagonals[1].second ) {
                diagonals[0].first.first->adj.bottomright = 0;
                diagonals[0].first.second->adj.topleft = 0;
            } else {
                diagonals[0].first.first->adj.bottomright = 0;
                diagonals[0].first.second->adj.topleft = 0;
                diagonals[1].first.first->adj.bottomleft = 0;
                diagonals[1].first.second->adj.topright = 0;
            }
        }
    }
}

inline int Heuristics::curves(PixelGraph &graph, PixelGraph::Node *a,
                              PixelGraph::Node *b)
{
    int count = 1;

    // b -> a
    // and then a -> b
    for ( int i = 0 ; i != 2 ; ++i ) {
        PixelGraph::Node *it = i ? a : b;
        PixelGraph::Node *prev = i ? b : a;
        int local_count = 0;

        // Used to avoid inifinite loops in circular-like edges
        PixelGraph::Node *const initial = it;

        while ( it->adjsize() == 2 ) {
            ++local_count;

            // Iterate to next
            {
                // There are only two values that won't be zero'ed
                // and one of them has the same value of prev
                guintptr aux = guintptr(it);
                aux = it->adj.top * guintptr(it - graph.width())
                    + it->adj.topright * guintptr(it - graph.width() + 1)
                    + it->adj.right * guintptr(it + 1)
                    + it->adj.bottomright * guintptr(it + graph.width() + 1)
                    + it->adj.bottom * guintptr(it + graph.width())
                    + it->adj.bottomleft * guintptr(it + graph.width() - 1)
                    + it->adj.left * guintptr(it - 1)
                    + it->adj.topleft * guintptr(it - graph.width() - 1)
                    - guintptr(prev);
                prev = it;
                it = reinterpret_cast<PixelGraph::Node*>(aux);
            }

            // Break infinite loops
            if ( it == initial )
                return local_count;
        }
        count += local_count;
    }

    return count;
}

inline void Heuristics::SparsePixels::operator ()(PixelGraph &graph, int radius)
{
    if ( !graph.width() || !graph.height() )
        return;

    // Clear weights
    for ( int i = 0 ; i != 2 ; ++i )
        diagonals[i].second = 0;

    // Compute begin and end nodes under a (2*radius)^2 window
    std::pair<int, int> begin(0, 0);

    // Get midpoint
    {
        // Branch misprediction proof operations
        // Both are diagonal nodes, then abs(x1 - x2) == 1
        int x1 = graph.toX(diagonals[0].first.first);
        int x2 = graph.toX(diagonals[0].first.second);
        begin.first = x1 + (x1 < x2);

        int y1 = graph.toY(diagonals[0].first.first);
        int y2 = graph.toY(diagonals[0].first.second);
        begin.second = y1 + (y1 < y2);
    }

    std::pair<int, int> end(begin.first + radius,
                            begin.second + radius);

    // Get beginning point
    {
        // Branch misprediction proof operations
        int aux = begin.first >= radius;
        begin.first -= radius;
        begin.first *= aux;

        aux = begin.second >= radius;
        begin.second -= radius;
        begin.second *= aux;
    }

    // Fix ending point if misplaced
    {
        // Branch misprediction proof operations
        int aux = end.first > graph.width();
        end.first = graph.width() * aux + end.first * (1 - aux);

        aux = end.second > graph.height();
        end.second = graph.height() * aux + end.second * (1 - aux);
    }

    // Iterate over nodes and count them
    for ( int i = begin.second ; i != end.second ; ++i ) {
        PixelGraph::Node *it = &graph[begin.first][i];
        for ( int j = begin.first ; j != end.first ; ++j, ++it ) {
            for ( int k = 0 ; k != 2 ; ++k )
                diagonals[k].second += similar_colors(it, diagonals[k].first);
        }
    }

    int minor = std::min(diagonals[0].second, diagonals[1].second);
    for ( int i = 0 ; i != 2 ; ++i )
        diagonals[i].second -= minor;
    std::swap(diagonals[0].second, diagonals[1].second);
}

inline bool
Heuristics::SparsePixels::similar_colors(PixelGraph::Node *n,
                                         Heuristics::SparsePixels::Edge edge)
{
    using colorspace::similar_colors;
    return (similar_colors(n->rgba, edge.first->rgba)
            || similar_colors(n->rgba, edge.second->rgba));
}

inline bool Heuristics::islands(PixelGraph &graph, PixelGraph::Node *a,
                               PixelGraph::Node *b)
{
    if ( a->adjsize() == 1 || b->adjsize() == 1 )
        return true;

    return false;
}

inline size_t Kopf2011::_count_edges(PixelGraph &graph)
{
    size_t count = 0;

    for ( PixelGraph::iterator it = graph.begin(), end = graph.end() ; it != end
              ; ++it ) {
        count += it->adjsize();
    }

    return count / 2;
}

} // namespace Tracer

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
