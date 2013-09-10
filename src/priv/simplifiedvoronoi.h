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

#ifndef LIBDEPIXELIZE_TRACER_SIMPLIFIEDVORONOI_H
#define LIBDEPIXELIZE_TRACER_SIMPLIFIEDVORONOI_H

#include "pixelgraph.h"
#include "colorspace.h"
#include "point.h"
#include "branchless.h"

namespace Tracer {

template<typename T>
class SimplifiedVoronoi
{
public:
    /**
     * The "smooth" attribute of each vertex is only accurate if edge is
     * visible. This decision was made because invisible edges will disappear
     * during polygon-union, the next phase of Kopf-Lischinski.
     */
    struct Cell
    {
        // There may not exist more than 8 vertices per cell and a
        // "small vector optimization" could improve the performance
        // by avoiding memory fragmentation. Serious testing is needed.

        // The vertices are filled in clockwise order
        std::vector< Point<T> > vertices;
        guint8 rgba[4];
    };

    typedef typename std::vector<Cell>::iterator iterator;
    typedef typename std::vector<Cell>::const_iterator const_iterator;
    typedef typename std::vector<Cell>::reverse_iterator reverse_iterator;

    typedef typename std::vector<Cell>::const_reverse_iterator
    const_reverse_iterator;

    /*
      It will work correctly if no crossing-edges are present.
     */
    SimplifiedVoronoi(const PixelGraph &graph);

    // Iterators
    iterator begin()
    {
        return _cells.begin();
    }

    const_iterator begin() const
    {
        return _cells.begin();
    }

    iterator end()
    {
        return _cells.end();
    }

    const_iterator end() const
    {
        return _cells.end();
    }

    reverse_iterator rbegin()
    {
        return _cells.rbegin();
    }

    const_reverse_iterator rbegin() const
    {
        return _cells.rbegin();
    }

    reverse_iterator rend()
    {
        return _cells.rend();
    }

    const_reverse_iterator rend() const
    {
        return _cells.rend();
    }

    // Capacity
    size_t size() const
    {
        return _cells.size();
    }

    int width() const
    {
        return _width;
    }

    int height() const
    {
        return _height;
    }

private:
    static Point<T> _midpoint(const Point<T> &p1, const Point<T> p2)
    {
        return Point<T>((p1.x + p2.x) / 2, (p1.y + p2.y) / 2);
    }

    static Point<T> _adjust(const Point<T> &p, T dx, T dy, bool smooth)
    {
        return Point<T>(p.x + dx, p.y + dy, smooth);
    }

    // these four functions should only be called by the constructor
    // if Inkscape ever move to C++11, these functions would be a great
    // fit for the lambda feature
    void _complexTopLeft(const PixelGraph::Node *const graph_it,
                         Cell *const cells_it, int x, int y);
    void _complexTopRight(const PixelGraph::Node *const graph_it,
                          Cell *const cells_it, int x, int y);
    void _complexBottomRight(const PixelGraph::Node *const graph_it,
                             Cell *const cells_it, int x, int y);
    void _complexBottomLeft(const PixelGraph::Node *const graph_it,
                            Cell *const cells_it, int x, int y);

    int _width;
    int _height;
    std::vector<Cell> _cells;
};

template<class T>
inline SimplifiedVoronoi<T>::SimplifiedVoronoi(const PixelGraph &graph) :
    _width(graph.width()),
    _height(graph.height()),
    _cells(graph.size())
{
    if (!graph.size())
        return;

    // ...the "center" cells first...
    if ( _width > 2 && _height > 2 ) {
        const PixelGraph::Node *graph_it = &*graph.begin() + _width + 1;
        Cell *cells_it = &_cells.front() + _width + 1;

        for ( int i = 1 ; i != _height - 1 ; ++i ) {
            for ( int j = 1 ; j != _width - 1 ; ++j, ++graph_it, ++cells_it ) {
                for ( int k = 0 ; k != 4 ; ++k )
                    cells_it->rgba[k] = graph_it->rgba[k];
                // Top-left
                _complexTopLeft(graph_it, cells_it, j, i);

                // Top-right
                _complexTopRight(graph_it, cells_it, j, i);

                // Bottom-right
                _complexBottomRight(graph_it, cells_it, j, i);

                // Bottom-left
                _complexBottomLeft(graph_it, cells_it, j, i);
            }
            // After the previous loop, 'it' is poiting to the last cell from
            // the row.
            // Go south, then first node in the row (increment 'it' by 1)
            // Go to the second node in the line (increment 'it' by 1)
            graph_it += 2;
            cells_it += 2;
        }
    }

    //  ...then the "top" cells...
    if ( _width > 2 ) {
        const PixelGraph::Node *graph_it = &*graph.begin() + 1;
        Cell *cells_it = &_cells.front() + 1;

        for ( int i = 1 ; i != _width - 1 ; ++i, ++graph_it, ++cells_it ) {
            for ( int j = 0 ; j != 4 ; ++j )
                cells_it->rgba[j] = graph_it->rgba[j];

            // Top-left
            cells_it->vertices.push_back(Point<T>(i, 0, false));

            // Top-right
            cells_it->vertices.push_back(Point<T>(i + 1, 0, false));

            // Bottom-right
            _complexBottomRight(graph_it, cells_it, i, 0);

            // Bottom-left
            _complexBottomLeft(graph_it, cells_it, i, 0);
        }
    }

    //  ...then the "bottom" cells...
    if ( _width > 2 && _height > 1 ) {
        // Node *it = &((*this)[1][_height - 1]);
        const PixelGraph::Node *graph_it
            = &*graph.begin() + (_height - 1) * _width + 1;
        Cell *cells_it = &_cells.front() + (_height - 1) * _width + 1;

        for ( int i = 1 ; i != _width - 1 ; ++i, ++graph_it, ++cells_it ) {
            for ( int j = 0 ; j != 4 ; ++j )
                cells_it->rgba[j] = graph_it->rgba[j];

            // Top-left
            _complexTopLeft(graph_it, cells_it, i, _height - 1);

            // Top-right
            _complexTopRight(graph_it, cells_it, i, _height - 1);

            // Bottom-right
            cells_it->vertices.push_back(Point<T>(i + 1, _height, false));

            // Bottom-left
            cells_it->vertices.push_back(Point<T>(i, _height, false));
        }
    }

    //  ...then the "left" cells...
    if ( _height > 2 ) {
        const PixelGraph::Node *graph_it = &*graph.begin() + _width;
        Cell *cells_it = &_cells.front() + _width;

        for ( int i = 1 ; i != _height - 1 ; ++i) {
            for ( int j = 0 ; j != 4 ; ++j )
                cells_it->rgba[j] = graph_it->rgba[j];

            // Top-left
            cells_it->vertices.push_back(Point<T>(0, i, false));

            // Top-right
            _complexTopRight(graph_it, cells_it, 0, i);

            // Bottom-right
            _complexBottomRight(graph_it, cells_it, 0, i);

            // Bottom-left
            cells_it->vertices.push_back(Point<T>(0, i + 1, false));

            graph_it += _width;
            cells_it += _width;
        }
    }

    // ...then the "right" cells...
    if ( _height > 2 && _width > 1 ) {
        const PixelGraph::Node *graph_it = &*graph.begin() + 2 * _width - 1;
        Cell *cells_it = &_cells.front() + 2 * _width - 1;

        for ( int i = 1 ; i != _height - 1 ; ++i ) {
            for ( int j = 0 ; j != 4 ; ++j )
                cells_it->rgba[j] = graph_it->rgba[j];

            // Top-left
            _complexTopLeft(graph_it, cells_it, _width - 1, i);

            // Top-right
            cells_it->vertices.push_back(Point<T>(_width, i, false));

            // Bottom-right
            cells_it->vertices.push_back(Point<T>(_width, i + 1, false));

            // Bottom-left
            _complexBottomLeft(graph_it, cells_it, _width - 1, i);

            graph_it += _width;
            cells_it += _width;
        }
    }

    //  ...and the 4 corner nodes
    // top-left
    {
        const PixelGraph::Node *graph_it = &*graph.begin();
        Cell *cells_it = &_cells.front();

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        cells_it->vertices.push_back(Point<T>(0, 0, false));

        // Top-right
        cells_it->vertices.push_back(Point<T>(1, 0, false));

        // Bottom-right
        if ( _width > 1 && _height > 1 )
            _complexBottomRight(graph_it, cells_it, 0, 0);
        else
            cells_it->vertices.push_back(Point<T>(1, 1, false));

        // Bottom-left
        cells_it->vertices.push_back(Point<T>(0, 1, false));
    }

    // top-right
    if ( _width > 1 ) {
        const PixelGraph::Node *graph_it = &*graph.begin() + _width - 1;
        Cell *cells_it = &_cells.front() + _width - 1;

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        cells_it->vertices.push_back(Point<T>(_width - 1, 0, false));

        // Top-right
        cells_it->vertices.push_back(Point<T>(_width, 0, false));

        // Bottom-right
        cells_it->vertices.push_back(Point<T>(_width, 1, false));

        // Bottom-left
        if ( _height > 1 )
            _complexBottomLeft(graph_it, cells_it, _width - 1, 0);
        else
            cells_it->vertices.push_back(Point<T>(_width - 1, 1, false));
    }

    // bottom-left
    if ( _height > 1 ) {
        const PixelGraph::Node *graph_it
            = &*graph.begin() + (_height - 1) * _width;
        Cell *cells_it = &_cells.front() + (_height - 1) * _width;

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        cells_it->vertices.push_back(Point<T>(0, _height - 1, false));

        // Top-right
        if ( _width > 1)
            _complexTopRight(graph_it, cells_it, 0, _height - 1);
        else
            cells_it->vertices.push_back(Point<T>(1, _height - 1, false));

        // Bottom-right
        cells_it->vertices.push_back(Point<T>(1, _height, false));

        // Bottom-left
        cells_it->vertices.push_back(Point<T>(0, _height, false));
    }

    // bottom-right
    if ( _width > 1 && _height > 1 ) {
        const PixelGraph::Node *graph_it
            = &*graph.begin() + _height * _width - 1;
        Cell *cells_it = &_cells.front() + _height * _width - 1;

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        _complexTopLeft(graph_it, cells_it, _width - 1, _height - 1);

        // Top-right
        cells_it->vertices.push_back(Point<T>(_width, _height - 1, false));

        // Bottom-right
        cells_it->vertices.push_back(Point<T>(_width, _height, false));

        // Bottom-left
        cells_it->vertices.push_back(Point<T>(_width - 1, _height, false));
    }
}

template<class T> inline void
SimplifiedVoronoi<T>::_complexTopLeft(const PixelGraph::Node *const graph_it,
                                      Cell *const cells_it, int x, int y)
{
    using colorspace::contour_edge;
    using colorspace::same_color;

    if ( graph_it->adj.topleft ) {
        // this and top-left are connected

        bool smooth[2] = {
            ( same_color(graph_it->rgba, (graph_it - _width - 1)->rgba)
              + graph_it->adj.left ),
            ( same_color(graph_it->rgba, (graph_it - _width - 1)->rgba)
              + graph_it->adj.top)
        };
        Point<T> borderMid = _midpoint(Point<T>(x, y), Point<T>(x - 1, y - 1));
        Point<T> vertices[2] = {
            _adjust(_midpoint(borderMid, Point<T>(x - 1, y)), .5, .5, smooth[0]),
            _adjust(_midpoint(borderMid, Point<T>(x, y - 1)), .5, .5, smooth[1])
        };

        if ( !smooth[0] ) {
            cells_it->vertices.push_back(vertices[0]);
            {
                Point<T> another = vertices[0];
                another.x += 0.1875
                    - ( graph_it->adj.bottomleft
                        - (graph_it - 1)->adj.bottomright )
                    * 0.1875;
                another.y += 0.5625
                    - ( graph_it->adj.bottomleft
                        + (graph_it - 1)->adj.bottomright )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x += 0.0625
                    - ( graph_it->adj.bottomleft
                        - (graph_it - 1)->adj.bottomright )
                    * 0.0625;
                another.y += 0.1875
                    - ( graph_it->adj.bottomleft
                        + (graph_it - 1)->adj.bottomright )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x -= 0.1875
                    - ( (graph_it - 1)->adj.topleft
                        + (graph_it - _width - 1)->adj.bottomleft )
                    * 0.0625;
                another.y -= 0.0625
                    + ( (graph_it - 1)->adj.topleft
                        - (graph_it - _width - 1)->adj.bottomleft )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                vertices[0].x -= 0.0625
                    + ( graph_it->adj.bottomleft
                        - (graph_it - _width - 1)->adj.bottomleft
                        - (graph_it - 1)->adj.bottomright
                        - (graph_it - 1)->adj.topleft )
                    * 0.03125;
                vertices[0].y += 0.0625
                    + ( (graph_it - _width - 1)->adj.bottomleft
                        - graph_it->adj.bottomleft
                        - (graph_it - 1)->adj.bottomright
                        - (graph_it - 1)->adj.topleft )
                    * 0.03125;
            }
        }

        cells_it->vertices.push_back(vertices[0]);

        if ( !smooth[1] ) {
            {
                Point<T> another = vertices[1];
                another.x += 0.0625
                    + ( (graph_it - _width - 1)->adj.topright
                        - graph_it->adj.topright
                        - (graph_it - _width)->adj.bottomright
                        - (graph_it - _width)->adj.topleft )
                    * 0.03125;
                another.y -= 0.0625
                    + ( graph_it->adj.topright
                        - (graph_it - _width - 1)->adj.topright
                        - (graph_it - _width)->adj.bottomright
                        - (graph_it - _width)->adj.topleft )
                    * 0.03125;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x -= 0.0625
                    + ( (graph_it - _width)->adj.topleft
                        - (graph_it - _width - 1)->adj.topright )
                    * 0.0625;
                another.y -= 0.1875
                    - ( (graph_it - _width)->adj.topleft
                        + (graph_it - _width - 1)->adj.topright )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x += 0.1875
                    - ( graph_it->adj.topright
                        + (graph_it - _width)->adj.bottomright )
                    * 0.0625;
                another.y += 0.0625
                    - ( graph_it->adj.topright
                        - (graph_it - _width)->adj.bottomright )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x += 0.5625
                    - ( graph_it->adj.topright
                        + (graph_it - _width)->adj.bottomright )
                    * 0.1875;
                another.y += 0.1875
                    - ( graph_it->adj.topright
                        - (graph_it - _width)->adj.bottomright )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
        }

        cells_it->vertices.push_back(vertices[1]);
    } else if ( (graph_it - 1)->adj.topright ) {
        // left and top are connected

        Point<T> vertex = _midpoint(_midpoint(Point<T>(x, y), Point<T>(x - 1, y - 1)),
                                    Point<T>(x, y));
        cells_it->vertices
            .push_back(_adjust(vertex, .5, .5, true));
    } else {
        // Connections don't affect the shape of this squared-like
        // pixel

        Point<T> vertex
            = _midpoint(Point<T>(x, y), Point<T>(x - 1, y - 1)) + Point<T>(.5, .5);

        // compute smoothness
        if ( graph_it->adj.left ) {
            // this and left are connected

            if ( !(graph_it - _width)->adj.left ) {
                // top and top-left are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it - _width)->rgba,
                                   (graph_it - _width - 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it - 1)->rgba,
                                   (graph_it - _width - 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it - _width)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            {
                                Point<T> another = vertex;
                                T amount = 0.125
                                    - ( ( (graph_it - _width)->adj.topleft
                                          + (graph_it - _width)->adj.bottomright )
                                        * 0.03125 );
                                another.x += amount;
                                another.y -= amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - _width)->adj.topleft;
                                another.x -= amount;
                                another.y -= 0.25 - amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - _width)->adj.bottomright;
                                another.x += 0.25 - amount;
                                another.y += amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it - _width)->adj.bottomright;
                                another.x += 0.75 - amount;
                                another.y += amount;
                                cells_it->vertices.push_back(another);
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - ( ( (graph_it - _width - 1)->adj.topright
                                      + (graph_it - _width - 1)->adj.bottomleft )
                                    * 0.03125 );
                            vertex.x -= amount;
                            vertex.y -= amount;
                        }
                    }
                } else {
                    // {this, left} is the pair with the angle closest to
                    // 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.top
                         ^ (graph_it - 1)->adj.top );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it - 1)->rgba)
                        + same_color(graph_it->rgba, (graph_it - _width)->rgba)
                        + same_color((graph_it - _width - 1)->rgba,
                                     (graph_it - 1)->rgba)
                        + same_color((graph_it - _width - 1)->rgba,
                                     (graph_it - _width)->rgba) == 2;
                }
            }
        } else if ( graph_it->adj.top ) {
            // this and top are connected

            if ( !(graph_it - 1)->adj.top ) {
                // left and top-left are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it - 1)->rgba,
                                   (graph_it - _width - 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it - _width)->rgba,
                                   (graph_it - _width - 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it - 1)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            cells_it->vertices.push_back(vertex);
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it - 1)->adj.bottomright;
                                another.x += amount;
                                another.y += 0.75 - amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - 1)->adj.bottomright;
                                another.x += amount;
                                another.y += 0.25 - amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - 1)->adj.topleft;
                                another.x -= 0.25 - amount;
                                another.y -= amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                T amount = 0.125
                                    - ( ( (graph_it - 1)->adj.topleft
                                          + (graph_it - 1)->adj.bottomright )
                                        * 0.03125 );
                                vertex.x -= amount;
                                vertex.y += amount;
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - ( ( (graph_it - _width - 1)->adj.bottomleft
                                      + (graph_it - _width - 1)->adj.topright )
                                    * 0.03125 );
                            vertex.x -= amount;
                            vertex.y -= amount;
                        }
                    }
                } else {
                    // {this, top} is the pair with the angle closest
                    // to 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.left
                         ^ (graph_it - _width)->adj.left );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it - _width)->rgba)
                        + same_color(graph_it->rgba, (graph_it - 1)->rgba)
                        + same_color((graph_it - _width - 1)->rgba,
                                     (graph_it - 1)->rgba)
                        + same_color((graph_it - _width - 1)->rgba,
                                     (graph_it - _width)->rgba) == 2;
                }
            }
        } else if ( (graph_it - 1)->adj.top ) {
            // left and top-left are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it - _width)->rgba,
                               (graph_it - _width - 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it - _width)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it - 1)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        {
                            Point<T> another = vertex;
                            T amount = 0.125
                                - 0.03125 * ((graph_it - _width)->adj.bottomright
                                             + (graph_it - _width)->adj.topleft);
                            another.x += amount;
                            another.y -= amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - _width)->adj.topleft;
                            another.x -= amount;
                            another.y -= 0.25 - amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - _width)->adj.bottomright;
                            another.x += 0.25 - amount;
                            another.y += amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it - _width)->adj.bottomright;
                            another.x += 0.75 - amount;
                            another.y += amount;
                            cells_it->vertices.push_back(another);
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {left, top-left} is the pair with the angle closest to
                // 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                cells_it->vertices.push_back(vertex);
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x += amount
                        * ( (graph_it - 1)->adj.bottomright
                            - graph_it->adj.bottomleft );
                    another.y += 0.75 - amount
                        * ( (graph_it - 1)->adj.bottomright
                            + graph_it->adj.bottomleft );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += amount
                        * ( ( graph_it - 1)->adj.bottomright
                            - graph_it->adj.bottomleft );
                    another.y += 0.25 - amount
                        * ( (graph_it - 1)->adj.bottomright
                            + graph_it->adj.bottomleft );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += amount
                        * ( (graph_it - _width - 1)->adj.topright
                            - (graph_it - _width)->adj.topleft );
                    another.y -= 0.25 - amount
                        * ( (graph_it - _width - 1)->adj.topright
                            + (graph_it - _width)->adj.topleft );
                    cells_it->vertices.push_back(another);
                }
                {
                    vertex.x += ( (graph_it - 1)->adj.bottomright
                                  + (graph_it - _width - 1)->adj.topright
                                  - graph_it->adj.bottomleft
                                  - (graph_it - _width)->adj.topleft )
                        * 0.03125;
                    vertex.y -= ( (graph_it - 1)->adj.bottomright
                                  - (graph_it - _width - 1)->adj.topright
                                  + graph_it->adj.bottomleft
                                  - (graph_it - _width)->adj.topleft )
                        * 0.03125;
                }
            }
        } else if ( (graph_it - _width)->adj.left ) {
            // top and top-left are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it - 1)->rgba,
                               (graph_it - _width - 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it - 1)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it - _width)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        cells_it->vertices.push_back(vertex);
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it - 1)->adj.bottomright;
                            another.x += amount;
                            another.y += 0.75 - amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - 1)->adj.bottomright;
                            another.x += amount;
                            another.y += 0.25 - amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - 1)->adj.topleft;
                            another.x -= 0.25 - amount;
                            another.y -= amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            T amount = 0.125
                                - 0.03125 * ((graph_it - 1)->adj.bottomright
                                             + (graph_it - 1)->adj.topleft);
                            vertex.x -= amount;
                            vertex.y += amount;
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {top, top-left} is the pair with the angle closest to
                // 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                {
                    Point<T> another = vertex;
                    another.x -= ( (graph_it - _width)->adj.bottomright
                                   - (graph_it - _width - 1)->adj.bottomleft
                                   + graph_it->adj.topright
                                   - (graph_it - 1)->adj.topleft )
                        * 0.03125;
                    another.y += ( (graph_it - _width)->adj.bottomright
                                   + (graph_it - _width - 1)->adj.bottomleft
                                   - graph_it->adj.topright
                                   - (graph_it - 1)->adj.topleft )
                        * 0.03125;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= 0.25 - amount
                        * ( (graph_it - _width - 1)->adj.bottomleft
                            + (graph_it - 1)->adj.topleft );
                    another.y += amount
                        * ( (graph_it - _width - 1)->adj.bottomleft
                            - (graph_it - 1)->adj.topleft );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += 0.25 - amount
                        * ( (graph_it - _width)->adj.bottomright
                            + graph_it->adj.topright );
                    another.y += amount
                        * ( (graph_it - _width)->adj.bottomright
                            - graph_it->adj.topright );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x += 0.75 - amount
                        * ( (graph_it - _width)->adj.bottomright
                            + graph_it->adj.topright );
                    another.y += amount
                        * ( (graph_it - _width)->adj.bottomright
                            - graph_it->adj.topright );
                    cells_it->vertices.push_back(another);
                }
            }
        } else {
            // there is a 4-color pattern, where the current node won't be
            // smooth
            vertex.smooth = false;
        }

        cells_it->vertices.push_back(vertex);
    }
}

template<class T> inline void
SimplifiedVoronoi<T>::_complexTopRight(const PixelGraph::Node *const graph_it,
                                       Cell *const cells_it, int x, int y)
{
    using colorspace::contour_edge;
    using colorspace::same_color;

    if ( graph_it->adj.topright ) {
        // this and top-right are connected

        bool smooth[2] = {
            ( same_color(graph_it->rgba, (graph_it - _width + 1)->rgba)
              + graph_it->adj.top ),
            ( same_color(graph_it->rgba, (graph_it - _width + 1)->rgba)
              + graph_it->adj.right )
        };
        Point<T> borderMid = _midpoint(Point<T>(x, y), Point<T>(x + 1, y - 1));
        Point<T> vertices[2] = {
            _adjust(_midpoint(borderMid, Point<T>(x, y - 1)), .5, .5, smooth[0]),
            _adjust(_midpoint(borderMid, Point<T>(x + 1, y)), .5, .5, smooth[1])
        };

        if ( !smooth[0] ) {
            cells_it->vertices.push_back(vertices[0]);
            {
                Point<T> another = vertices[0];
                another.x -= 0.5625
                    - ( graph_it->adj.topleft
                        + (graph_it - _width)->adj.bottomleft )
                    * 0.1875;
                another.y += 0.1875
                    - ( graph_it->adj.topleft
                        - (graph_it - _width)->adj.bottomleft )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x -= 0.1875
                    - ( graph_it->adj.topleft
                        + (graph_it - _width)->adj.bottomleft )
                    * 0.0625;
                another.y += 0.0625
                    - ( graph_it->adj.topleft
                        - (graph_it - _width)->adj.bottomleft )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x += 0.0625
                    + ( (graph_it - _width)->adj.topright
                        - (graph_it - _width + 1)->adj.topleft )
                    * 0.0625;
                another.y -= 0.1875
                    - ( (graph_it - _width)->adj.topright
                        + (graph_it - _width + 1)->adj.topleft )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                vertices[0].x -= 0.0625
                    + ( (graph_it - _width + 1)->adj.topleft
                        - graph_it->adj.topleft
                        - (graph_it - _width)->adj.bottomleft
                        - (graph_it - _width)->adj.topright )
                    * 0.03125;
                vertices[0].y -= 0.0625
                    + ( graph_it->adj.topleft
                        - (graph_it - _width + 1)->adj.topleft
                        - (graph_it - _width)->adj.bottomleft
                        - (graph_it - _width)->adj.topright )
                    * 0.03125;
            }
        }

        cells_it->vertices.push_back(vertices[0]);

        if ( !smooth[1] ) {
            {
                Point<T> another = vertices[1];
                another.x += 0.0625
                    + ( graph_it->adj.bottomright
                        - (graph_it - _width + 1)->adj.bottomright
                        - (graph_it + 1)->adj.bottomleft
                        - (graph_it + 1)->adj.topright )
                    * 0.03125;
                another.y += 0.0625
                    + ( (graph_it - _width + 1)->adj.bottomright
                        - graph_it->adj.bottomright
                        - (graph_it + 1)->adj.bottomleft
                        - (graph_it + 1)->adj.topright )
                    * 0.03125;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x += 0.1875
                    - ( (graph_it + 1)->adj.topright
                        + (graph_it - _width + 1)->adj.bottomright )
                    * 0.0625;
                another.y -= 0.0625
                    + ( (graph_it + 1)->adj.topright
                        - (graph_it - _width + 1)->adj.bottomright )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x -= 0.0625
                    - ( graph_it->adj.bottomright
                        - (graph_it + 1)->adj.bottomleft )
                    * 0.0625;
                another.y += 0.1875
                    - ( graph_it->adj.bottomright
                        + (graph_it + 1)->adj.bottomleft )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x -= 0.1875
                    - ( graph_it->adj.bottomright
                        - (graph_it + 1)->adj.bottomleft )
                    * 0.1875;
                another.y += 0.5625
                    - ( graph_it->adj.bottomright
                        + (graph_it + 1)->adj.bottomleft )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
        }

        cells_it->vertices.push_back(vertices[1]);
    } else if ( (graph_it + 1)->adj.topleft ) {
        // right and top are connected

        Point<T> vertex = _midpoint(_midpoint(Point<T>(x, y), Point<T>(x + 1, y - 1)),
                                    Point<T>(x, y));
        cells_it->vertices
            .push_back(_adjust(vertex, .5, .5, true));
    } else {
        // Connections don't affect the shape of this squared-like
        // pixel

        Point<T> vertex
            = _midpoint(Point<T>(x, y), Point<T>(x + 1, y - 1)) + Point<T>(.5, .5);

        // compute smoothness
        if ( graph_it->adj.right ) {
            // this and right are connected

            if ( !(graph_it - _width)->adj.right ) {
                // top and top-right are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it - _width)->rgba,
                                   (graph_it - _width + 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it + 1)->rgba,
                                   (graph_it - _width + 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it - _width)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            cells_it->vertices.push_back(vertex);
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it - _width)->adj.bottomleft;
                                another.x -= 0.75 - amount;
                                another.y += amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - _width)->adj.bottomleft;
                                another.x -= 0.25 - amount;
                                another.y += amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - _width)->adj.topright;
                                another.x += amount;
                                another.y -= 0.25 - amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                T amount = 0.125
                                    - ( ( (graph_it - _width)->adj.topright
                                          + (graph_it - _width)->adj.bottomleft )
                                        * 0.03125 );
                                vertex.x -= amount;
                                vertex.y -= amount;
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - ( ( (graph_it - _width + 1)->adj.topleft
                                      + (graph_it - _width + 1)->adj.bottomright )
                                    * 0.03125 );
                            vertex.x += amount;
                            vertex.y -= amount;
                        }
                    }
                } else {
                    // {this, right} is the pair with the angle closest to
                    // 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.top
                         ^ (graph_it + 1)->adj.top );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it + 1)->rgba)
                        + same_color(graph_it->rgba, (graph_it - _width)->rgba)
                        + same_color((graph_it - _width + 1)->rgba,
                                     (graph_it + 1)->rgba)
                        + same_color((graph_it - _width + 1)->rgba,
                                     (graph_it - _width)->rgba) == 2;
                }
            }
        } else if ( graph_it->adj.top ) {
            // this and top are connected

            if ( !(graph_it + 1)->adj.top ) {
                // right and top-right are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it + 1)->rgba,
                                   (graph_it - _width + 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it - _width)->rgba,
                                   (graph_it - _width + 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it + 1)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            {
                                Point<T> another = vertex;
                                T amount = 0.125
                                    - ( ( (graph_it + 1)->adj.topright
                                          + (graph_it + 1)->adj.bottomleft )
                                        * 0.03125 );
                                another.x += amount;
                                another.y += amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + 1)->adj.topright;
                                another.x += 0.25 - amount;
                                another.y -= amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + 1)->adj.bottomleft;
                                another.x -= amount;
                                another.y += 0.25 - amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it + 1)->adj.bottomleft;
                                another.x -= amount;
                                another.y += 0.75 - amount;
                                cells_it->vertices.push_back(another);
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - 0.03125 * ((graph_it - _width + 1)->adj.bottomright
                                             + (graph_it - _width + 1)->adj.topleft);
                            vertex.x += amount;
                            vertex.y -= amount;
                        }
                    }
                } else {
                    // {this, top} is the pair with the angle closest to
                    // 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.right
                         ^ (graph_it - _width)->adj.right );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it - _width)->rgba)
                        + same_color(graph_it->rgba, (graph_it + 1)->rgba)
                        + same_color((graph_it - _width + 1)->rgba,
                                     (graph_it + 1)->rgba)
                        + same_color((graph_it - _width + 1)->rgba,
                                     (graph_it - _width)->rgba) == 2;
                }
            }
        } else if ( (graph_it + 1)->adj.top ) {
            // right and top-right are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it - _width)->rgba,
                               (graph_it - _width + 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it - _width)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it + 1)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        cells_it->vertices.push_back(vertex);
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it - _width)->adj.bottomleft;
                            another.x -= 0.75 - amount;
                            another.y += amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - _width)->adj.bottomleft;
                            another.x -= 0.25 - amount;
                            another.y += amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - _width)->adj.topright;
                            another.x += amount;
                            another.y -= 0.25 - amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            T amount = 0.125
                                - 0.03125 * ((graph_it - _width)->adj.bottomleft
                                             + (graph_it - _width)->adj.topright);
                            vertex.x -= amount;
                            vertex.y -= amount;
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {right, top-right} is the pair with the angle closest to
                // 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                {
                    Point<T> another = vertex;
                    another.x -= ( (graph_it + 1)->adj.bottomleft
                                   + (graph_it - _width + 1)->adj.topleft
                                   - graph_it->adj.bottomright
                                   - (graph_it - _width)->adj.topright )
                        * 0.03125;
                    another.y -= ( (graph_it + 1)->adj.bottomleft
                                   - (graph_it - _width + 1)->adj.topleft
                                   + graph_it->adj.bottomright
                                   - (graph_it - _width)->adj.topright )
                        * 0.03125;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= amount
                        * ( (graph_it - _width + 1)->adj.topleft
                            - (graph_it - _width)->adj.topright );
                    another.y -= 0.25 - amount
                        * ( (graph_it - _width + 1)->adj.topleft
                            + (graph_it - _width)->adj.topright );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= amount
                        * ( (graph_it + 1)->adj.bottomleft
                            - graph_it->adj.bottomright );
                    another.y += 0.25 - amount
                        * ( (graph_it + 1)->adj.bottomleft
                            + graph_it->adj.bottomright );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x -= amount
                        * ( (graph_it + 1)->adj.bottomleft
                            - graph_it->adj.bottomright );
                    another.y += 0.75 - amount
                        * ( (graph_it + 1)->adj.bottomleft
                            + graph_it->adj.bottomright );
                    cells_it->vertices.push_back(another);
                }
            }
        } else if ( (graph_it - _width)->adj.right ) {
            // top and top-right are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it + 1)->rgba,
                               (graph_it - _width + 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it + 1)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it - _width)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        {
                            Point<T> another = vertex;
                            T amount = 0.125
                                - 0.03125 * ((graph_it + 1)->adj.bottomleft
                                             + (graph_it + 1)->adj.topright);
                            another.x += amount;
                            another.y += amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + 1)->adj.topright;
                            another.x += 0.25 - amount;
                            another.y -= amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + 1)->adj.bottomleft;
                            another.x -= amount;
                            another.y += 0.25 - amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it + 1)->adj.bottomleft;
                            another.x -= amount;
                            another.y += 0.75 - amount;
                            cells_it->vertices.push_back(another);
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {top, top-right} is the pair with the angle closest to
                // 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                cells_it->vertices.push_back(vertex);
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x -= 0.75 - amount
                        * ( (graph_it - _width)->adj.bottomleft
                            + graph_it->adj.topleft );
                    another.y += amount
                        * ( (graph_it - _width)->adj.bottomleft
                            - graph_it->adj.topleft );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= 0.25 - amount
                        * ( (graph_it - _width)->adj.bottomleft
                            + graph_it->adj.topleft );
                    another.y += amount
                        * ( (graph_it - _width)->adj.bottomleft
                            - graph_it->adj.topleft );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += 0.25 - amount
                        * ( (graph_it - _width + 1)->adj.bottomright
                            + (graph_it + 1)->adj.topright );
                    another.y += amount
                        * ( (graph_it - _width + 1)->adj.bottomright
                            - (graph_it + 1)->adj.topright );
                    cells_it->vertices.push_back(another);
                }
                {
                    vertex.x += ( (graph_it - _width)->adj.bottomleft
                                  - (graph_it - _width + 1)->adj.bottomright
                                  + graph_it->adj.topleft
                                  - (graph_it + 1)->adj.topright )
                        * 0.03125;
                    vertex.y += ( (graph_it - _width)->adj.bottomleft
                                  + (graph_it - _width + 1)->adj.bottomright
                                  - graph_it->adj.topleft
                                  - (graph_it + 1)->adj.topright )
                        * 0.03125;
                }
            }
        } else {
            // there is a 4-color pattern, where the current node
            // won't be smooth
            vertex.smooth = false;
        }

        cells_it->vertices.push_back(vertex);
    }
}

template<class T> inline void
SimplifiedVoronoi<T>::_complexBottomRight(const PixelGraph::Node *const graph_it,
                                          Cell *const cells_it, int x, int y)
{
    using colorspace::contour_edge;
    using colorspace::same_color;

    if ( graph_it->adj.bottomright ) {
        // this and bottom-right are connected

        bool smooth[2] = {
            ( same_color(graph_it->rgba, (graph_it + _width + 1)->rgba)
              + graph_it->adj.right ),
            ( same_color(graph_it->rgba, (graph_it + _width + 1)->rgba)
              + graph_it->adj.bottom )
        };
        Point<T> borderMid = _midpoint(Point<T>(x, y), Point<T>(x + 1, y + 1));
        Point<T> vertices[2] = {
            _adjust(_midpoint(borderMid, Point<T>(x + 1, y)), .5, .5, smooth[0]),
            _adjust(_midpoint(borderMid, Point<T>(x, y + 1)), .5, .5, smooth[1])
        };

        if ( !smooth[0] ) {
            cells_it->vertices.push_back(vertices[0]);
            {
                Point<T> another = vertices[0];
                another.x -= 0.1875
                    - ( graph_it->adj.topright
                        - (graph_it + 1)->adj.topleft )
                    * 0.1875;
                another.y -= 0.5625
                    - ( graph_it->adj.topright
                        + (graph_it + 1)->adj.topleft )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x -= 0.0625
                    - ( graph_it->adj.topright
                        - (graph_it + 1)->adj.topleft )
                    * 0.0625;
                another.y -= 0.1875
                    - ( graph_it->adj.topright
                        + (graph_it + 1)->adj.topleft )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x += 0.1875
                    - ( (graph_it + 1)->adj.bottomright
                        + (graph_it + _width + 1)->adj.topright )
                    * 0.0625;
                another.y += 0.0625
                    + ( (graph_it + 1)->adj.bottomright
                        - (graph_it + _width + 1)->adj.topright )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                vertices[0].x += 0.0625
                    + ( graph_it->adj.topright
                        - (graph_it + _width + 1)->adj.topright
                        - (graph_it + 1)->adj.topleft
                        - (graph_it + 1)->adj.bottomright )
                    * 0.03125;
                vertices[0].y -= 0.0625
                    + ( (graph_it + _width + 1)->adj.topright
                        - graph_it->adj.topright
                        - (graph_it + 1)->adj.topleft
                        - (graph_it + 1)->adj.bottomright )
                    * 0.03125;
            }
        }

        cells_it->vertices.push_back(vertices[0]);

        if ( !smooth[1] ) {
            {
                Point<T> another = vertices[1];
                another.x -= 0.0625
                    + ( (graph_it + _width + 1)->adj.bottomleft
                        - graph_it->adj.bottomleft
                        - (graph_it + _width)->adj.topleft
                        - (graph_it + _width)->adj.bottomright )
                    * 0.03125;
                another.y += 0.0625
                    + ( graph_it->adj.bottomleft
                        - (graph_it + _width + 1)->adj.bottomleft
                        - (graph_it + _width)->adj.topleft
                        - (graph_it + _width)->adj.bottomright )
                    * 0.03125;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x += 0.0625
                    + ( (graph_it + _width)->adj.bottomright
                        - (graph_it + _width + 1)->adj.bottomleft )
                    * 0.0625;
                another.y += 0.1875
                    - ( (graph_it + _width)->adj.bottomright
                        + (graph_it + _width + 1)->adj.bottomleft )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x -= 0.1875
                    - ( graph_it->adj.bottomleft
                        + (graph_it + _width)->adj.topleft )
                    * 0.0625;
                another.y -= 0.0625
                    - ( graph_it->adj.bottomleft
                        - (graph_it + _width)->adj.topleft )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x -= 0.5625
                    - ( graph_it->adj.bottomleft
                        + (graph_it + _width)->adj.topleft )
                    * 0.1875;
                another.y -= 0.1875
                    - ( graph_it->adj.bottomleft
                        - (graph_it + _width)->adj.topleft )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
        }

        cells_it->vertices.push_back(vertices[1]);
    } else if ( (graph_it + 1)->adj.bottomleft ) {
        // right and bottom are connected

        Point<T> vertex = _midpoint(_midpoint(Point<T>(x, y), Point<T>(x + 1, y + 1)),
                                    Point<T>(x, y));
        cells_it->vertices
            .push_back(_adjust(vertex, .5, .5, true));
    } else {
        // Connections don't affect the shape of this squared-like
        // pixel

        Point<T> vertex
            = _midpoint(Point<T>(x, y), Point<T>(x + 1, y + 1)) + Point<T>(.5, .5);

        // compute smoothness
        if ( graph_it->adj.right ) {
            // this and right are connected

            if ( !(graph_it + _width)->adj.right
                 && !( graph_it->adj.bottom && (graph_it + 1)->adj.bottom ) ) {
                // bottom and bottom-right are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it + _width)->rgba,
                                   (graph_it + _width + 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it + 1)->rgba,
                                   (graph_it + _width + 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it + _width)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            {
                                Point<T> another = vertex;
                                T amount = 0.125
                                    - ( 0.03125
                                        * ( (graph_it + _width)->adj.bottomright
                                            + (graph_it + _width)->adj.topleft ) );
                                another.x -= amount;
                                another.y += amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + _width)->adj.bottomright;
                                another.x += amount;
                                another.y += 0.25 - amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + _width)->adj.topleft;
                                another.x -= 0.25 - amount;
                                another.y -= amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it + _width)->adj.topleft;
                                another.x -= 0.75 - amount;
                                another.y -= amount;
                                cells_it->vertices.push_back(another);
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - ( ( (graph_it + _width + 1)->adj.bottomleft
                                      + (graph_it + _width + 1)->adj.topright )
                                    * 0.03125 );
                            vertex.x += amount;
                            vertex.y += amount;
                        }
                    }
                } else {
                    // {this, right} is the pair with the angle
                    // closest to 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( vertex.smooth = graph_it->adj.bottom
                         ^ (graph_it + 1)->adj.bottom );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it + 1)->rgba)
                        + same_color(graph_it->rgba, (graph_it + _width)->rgba)
                        + same_color((graph_it + _width + 1)->rgba,
                                     (graph_it + 1)->rgba)
                        + same_color((graph_it + _width + 1)->rgba,
                                     (graph_it + _width)->rgba) == 2;
                }
            }
        } else if ( graph_it->adj.bottom ) {
            // this and bottom are connected

            if ( !(graph_it + 1)->adj.bottom
                 && !( graph_it->adj.right && (graph_it + _width)->adj.right ) ) {
                // right and bottom-right are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it + 1)->rgba,
                                   (graph_it + _width + 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it + _width)->rgba,
                                   (graph_it + _width + 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it + 1)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            cells_it->vertices.push_back(vertex);
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it + 1)->adj.topleft;
                                another.x -= amount;
                                another.y -= 0.75 - amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + 1)->adj.topleft;
                                another.x -= amount;
                                another.y -= 0.25 - amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + 1)->adj.bottomright;
                                another.x += 0.25 - amount;
                                another.y += amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                T amount = 0.125
                                    - 0.03125 * ((graph_it + 1)->adj.bottomright
                                                 + (graph_it + 1)->adj.topleft);
                                vertex.x += amount;
                                vertex.y -= amount;
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - ( ( (graph_it + _width + 1)->adj.topright
                                      + (graph_it + _width + 1)->adj.bottomleft )
                                    * 0.03125 );
                            vertex.x += amount;
                            vertex.y += amount;
                        }
                    }
                } else {
                    // {this, bottom} is the pair with the angle
                    // closest to 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.right
                         ^ (graph_it + _width)->adj.right );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it + _width)->rgba)
                        + same_color(graph_it->rgba, (graph_it + 1)->rgba)
                        + same_color((graph_it + _width + 1)->rgba,
                                     (graph_it + 1)->rgba)
                        + same_color((graph_it + _width + 1)->rgba,
                                     (graph_it + _width)->rgba) == 2;
                }
            }
        } else if ( (graph_it + 1)->adj.bottom ) {
            // right and bottom-right are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it + _width)->rgba,
                               (graph_it + _width + 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it + _width)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it + 1)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        {
                            Point<T> another = vertex;
                            T amount = 0.125
                                - 0.03125 * ((graph_it + _width)->adj.topleft
                                             + (graph_it + _width)->adj.bottomright);
                            another.x -= amount;
                            another.y += amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + _width)->adj.bottomright;
                            another.x += amount;
                            another.y += 0.25 - amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + _width)->adj.topleft;
                            another.x -= 0.25 - amount;
                            another.y -= amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it + _width)->adj.topleft;
                            another.x -= 0.75 - amount;
                            another.y -= amount;
                            cells_it->vertices.push_back(another);
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {right, bottom-right} is the pair with the
                // angle closest to 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                cells_it->vertices.push_back(vertex);
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x -= amount
                        * ( (graph_it + 1)->adj.topleft
                            - graph_it->adj.topright );
                    another.y -= 0.75 - amount
                        * ( (graph_it + 1)->adj.topleft
                            + graph_it->adj.topright );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= amount
                        * ( (graph_it + 1)->adj.topleft
                            - graph_it->adj.topright );
                    another.y -= 0.25 - amount
                        * ( (graph_it + 1)->adj.topleft
                            + graph_it->adj.topright );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= amount
                        * ( (graph_it + _width + 1)->adj.bottomleft
                            - (graph_it + _width)->adj.bottomright );
                    another.y += 0.25 - amount
                        * ( (graph_it + _width + 1)->adj.bottomleft
                            + (graph_it + _width)->adj.bottomright );
                    cells_it->vertices.push_back(another);
                }
                {
                    vertex.x -= ( (graph_it + 1)->adj.topleft
                                  + (graph_it + _width + 1)->adj.bottomleft
                                  - graph_it->adj.topright
                                  - (graph_it + _width)->adj.bottomright )
                        * 0.03125;
                    vertex.y += ( (graph_it + 1)->adj.topleft
                                  - (graph_it + _width + 1)->adj.bottomleft
                                  + graph_it->adj.topright
                                  - (graph_it + _width)->adj.bottomright )
                        * 0.03125;
                }
            }
        } else if ( (graph_it + _width)->adj.right ) {
            // bottom and bottom-right are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it + 1)->rgba,
                               (graph_it + _width + 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it + 1)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it + _width)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        cells_it->vertices.push_back(vertex);
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it + 1)->adj.topleft;
                            another.x -= amount;
                            another.y -= 0.75 - amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + 1)->adj.topleft;
                            another.x -= amount;
                            another.y -= 0.25 - amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + 1)->adj.bottomright;
                            another.x += 0.25 - amount;
                            another.y += amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            T amount = 0.125
                                - 0.03125 * ((graph_it + 1)->adj.topleft
                                             + (graph_it + 1)->adj.bottomright);
                            vertex.x += amount;
                            vertex.y -= amount;
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {bottom, bottom-right} is the pair with the
                // angle closest to 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                {
                    Point<T> another = vertex;
                    T amount = 0.03125;
                    another.x += amount
                        * ( (graph_it + _width)->adj.topleft
                            - (graph_it + _width + 1)->adj.topright
                            + graph_it->adj.bottomleft
                            - (graph_it + 1)->adj.bottomright );
                    another.y -= amount
                        * ( (graph_it + _width)->adj.topleft
                            + (graph_it + _width + 1)->adj.topright
                            - graph_it->adj.bottomleft
                            - (graph_it + 1)->adj.bottomright );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += 0.25 - amount
                        * ( (graph_it + _width + 1)->adj.topright
                            + (graph_it + 1)->adj.bottomright );
                    another.y -= amount
                        * ( (graph_it + _width + 1)->adj.topright
                            - (graph_it + 1)->adj.bottomright );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= 0.25 - amount
                        * ( (graph_it + _width)->adj.topleft
                            + graph_it->adj.bottomleft );
                    another.y -= amount
                        * ( (graph_it + _width)->adj.topleft
                            - graph_it->adj.bottomleft );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x -= 0.75 - amount
                        * ( (graph_it + _width)->adj.topleft
                            + graph_it->adj.bottomleft );
                    another.y -= amount
                        * ( (graph_it + _width)->adj.topleft
                            - graph_it->adj.bottomleft );
                    cells_it->vertices.push_back(another);
                }
            }
        } else {
            // there is a 4-color pattern, where the current node
            // won't be smooth
            vertex.smooth = false;
        }

        cells_it->vertices.push_back(vertex);
    }
}

template<class T> inline void
SimplifiedVoronoi<T>::_complexBottomLeft(const PixelGraph::Node *const graph_it,
                                         Cell *const cells_it, int x, int y)
{
    using colorspace::contour_edge;
    using colorspace::same_color;

    if ( graph_it->adj.bottomleft ) {
        // this and bottom-left are connected

        bool smooth[2] = {
            ( same_color(graph_it->rgba, (graph_it + _width - 1)->rgba)
              + graph_it->adj.bottom ),
            ( same_color(graph_it->rgba, (graph_it + _width - 1)->rgba)
              + graph_it->adj.left )
        };
        Point<T> borderMid = _midpoint(Point<T>(x, y), Point<T>(x - 1, y + 1));
        Point<T> vertices[2] = {
            _adjust(_midpoint(borderMid, Point<T>(x, y + 1)), .5, .5, smooth[0]),
            _adjust(_midpoint(borderMid, Point<T>(x - 1, y)), .5, .5, smooth[1])
        };

        if ( !smooth[0] ) {
            cells_it->vertices.push_back(vertices[0]);
            {
                Point<T> another = vertices[0];
                another.x += 0.5625
                    - ( graph_it->adj.bottomright
                        + (graph_it + _width)->adj.topright )
                    * 0.1875;
                another.y -= 0.1875
                    - ( graph_it->adj.bottomright
                        - (graph_it + _width)->adj.topright )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x += 0.1875
                    - ( graph_it->adj.bottomright
                        + (graph_it + _width)->adj.topright )
                    * 0.0625;
                another.y -= 0.0625
                    - ( graph_it->adj.bottomright
                        - (graph_it + _width)->adj.topright )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[0];
                another.x -= 0.0625
                    + ( (graph_it + _width)->adj.bottomleft
                        - (graph_it + _width - 1)->adj.bottomright )
                    * 0.0625;
                another.y += 0.1875
                    - ( (graph_it + _width)->adj.bottomleft
                        + (graph_it + _width - 1)->adj.bottomright )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                vertices[0].x += 0.0625
                    + ( (graph_it + _width - 1)->adj.bottomright
                        - graph_it->adj.bottomright
                        - (graph_it + _width)->adj.topright
                        - (graph_it + _width)->adj.bottomleft )
                    * 0.03125;
                vertices[0].y += 0.0625
                    + ( graph_it->adj.bottomright
                        - (graph_it + _width - 1)->adj.bottomright
                        - (graph_it + _width)->adj.topright
                        - (graph_it + _width)->adj.bottomleft )
                    * 0.03125;
            }
        }

        cells_it->vertices.push_back(vertices[0]);

        if ( !smooth[1] ) {
            {
                Point<T> another = vertices[1];
                another.x -= 0.0625
                    + ( graph_it->adj.topleft
                        - (graph_it + _width - 1)->adj.topleft
                        - (graph_it - 1)->adj.topright
                        - (graph_it - 1)->adj.bottomleft )
                    * 0.03125;
                another.y -= 0.0625
                    + ( (graph_it + _width - 1)->adj.topleft
                        - graph_it->adj.topleft
                        - (graph_it - 1)->adj.topright
                        - (graph_it - 1)->adj.bottomleft )
                    * 0.03125;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x -= 0.1875
                    - ( (graph_it - 1)->adj.bottomleft
                        + (graph_it + _width - 1)->adj.topleft )
                    * 0.0625;
                another.y += 0.0625
                    + ( (graph_it - 1)->adj.bottomleft
                        - (graph_it + _width - 1)->adj.topleft )
                    * 0.0625;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x += 0.0625
                    - ( graph_it->adj.topleft
                        - (graph_it - 1)->adj.topright )
                    * 0.0625;
                another.y -= 0.1875
                    - ( graph_it->adj.topleft
                        + (graph_it - 1)->adj.topright )
                    * 0.0625;
                another.smooth = true;
                cells_it->vertices.push_back(another);
            }
            {
                Point<T> another = vertices[1];
                another.x += 0.1875
                    - ( graph_it->adj.topleft
                        - (graph_it - 1)->adj.topright )
                    * 0.1875;
                another.y -= 0.5625
                    - ( graph_it->adj.topleft
                        + (graph_it - 1)->adj.topright )
                    * 0.1875;
                cells_it->vertices.push_back(another);
            }
        }

        cells_it->vertices.push_back(vertices[1]);
    } else if ( (graph_it - 1)->adj.bottomright ) {
        // left and bottom are connected

        Point<T> vertex = _midpoint(_midpoint(Point<T>(x, y), Point<T>(x - 1, y + 1)),
                                    Point<T>(x, y));
        cells_it->vertices
            .push_back(_adjust(vertex, .5, .5, true));
    } else {
        // Connections don't affect the shape of this squared-like
        // pixel

        Point<T> vertex
            = _midpoint(Point<T>(x, y), Point<T>(x - 1, y + 1)) + Point<T>(.5, .5);

        // compute smoothness
        if ( graph_it->adj.left ) {
            // this and left are connected

            if ( !(graph_it + _width)->adj.left ) {
                // bottom and bottom-left are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it + _width)->rgba,
                                   (graph_it + _width - 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it - 1)->rgba,
                                   (graph_it + _width - 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it + _width)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            cells_it->vertices.push_back(vertex);
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it + _width)->adj.topright;
                                another.x += 0.75 - amount;
                                another.y -= amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + _width)->adj.topright;
                                another.x += 0.25 - amount;
                                another.y -= amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it + _width)->adj.bottomleft;
                                another.x -= amount;
                                another.y += 0.25 - amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                T amount = 0.125
                                    - ( ( (graph_it + _width)->adj.bottomleft
                                          + (graph_it + _width)->adj.topright )
                                        * 0.03125 );
                                vertex.x += amount;
                                vertex.y += amount;
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - ( ( (graph_it + _width - 1)->adj.bottomright
                                      + (graph_it + _width - 1)->adj.topleft )
                                    * 0.03125 );
                            vertex.x -= amount;
                            vertex.y += amount;
                        }
                    }
                } else {
                    // {this, left} is the pair with the angle closest to
                    // 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.bottom
                         ^ (graph_it - 1)->adj.bottom );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it - 1)->rgba)
                        + same_color(graph_it->rgba, (graph_it + _width)->rgba)
                        + same_color((graph_it + _width - 1)->rgba,
                                     (graph_it - 1)->rgba)
                        + same_color((graph_it + _width - 1)->rgba,
                                     (graph_it + _width)->rgba) == 2;
                }
            }
        } else if ( graph_it->adj.bottom ) {
            // this and bottom are connected

            if ( !(graph_it - 1)->adj.bottom ) {
                // left and bottom-left are disconnected

                bool foreign_is_contour
                    = contour_edge((graph_it - 1)->rgba,
                                   (graph_it + _width - 1)->rgba);

                bool twin_is_contour
                    = contour_edge((graph_it + _width)->rgba,
                                   (graph_it + _width - 1)->rgba);

                bool another_is_contour
                    = contour_edge(graph_it->rgba, (graph_it - 1)->rgba);

                if ( another_is_contour
                     + twin_is_contour
                     + foreign_is_contour == 2 ) {
                    vertex.smooth = !foreign_is_contour;

                    if ( !vertex.smooth ) {
                        if ( another_is_contour ) {
                            {
                                Point<T> another = vertex;
                                T amount = 0.125
                                    - ( ( (graph_it - 1)->adj.bottomleft
                                          + (graph_it - 1)->adj.topright )
                                        * 0.03125 );
                                another.x -= amount;
                                another.y -= amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - 1)->adj.bottomleft;
                                another.x -= 0.25 - amount;
                                another.y += amount;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.0625
                                    * (graph_it - 1)->adj.topright;
                                another.x += amount;
                                another.y -= 0.25 - amount;
                                another.smooth = true;
                                cells_it->vertices.push_back(another);
                            }
                            {
                                Point<T> another = vertex;
                                T amount = 0.1875
                                    * (graph_it - 1)->adj.topright;
                                another.x += amount;
                                another.y -= 0.75 - amount;
                                cells_it->vertices.push_back(another);
                            }
                        } else if ( twin_is_contour ) {
                            T amount = 0.125
                                - 0.03125 * ((graph_it + _width - 1)->adj.topleft
                                             + (graph_it + _width - 1)->adj.bottomright);
                            vertex.x -= amount;
                            vertex.y += amount;
                        }
                    }
                } else {
                    // {this, bottom} is the pair with the angle closest to
                    // 180 degrees
                    vertex.smooth = true;
                }
            } else {
                // there might be 2-color, then vertex.smooth = true

                // or it might be 1-color and doesn't matter,
                // because the current node will disappear
                vertex.smooth
                    = !( graph_it->adj.left
                         ^ (graph_it + _width)->adj.left );

                if ( vertex.smooth ) {
                    vertex.smooth
                        = same_color(graph_it->rgba, (graph_it + _width)->rgba)
                        + same_color(graph_it->rgba, (graph_it - 1)->rgba)
                        + same_color((graph_it + _width - 1)->rgba,
                                     (graph_it - 1)->rgba)
                        + same_color((graph_it + _width - 1)->rgba,
                                     (graph_it + _width)->rgba) == 2;
                }
            }
        } else if ( (graph_it - 1)->adj.bottom ) {
            // left and bottom-left are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it + _width)->rgba,
                               (graph_it + _width - 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it + _width)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it - 1)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        cells_it->vertices.push_back(vertex);
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it + _width)->adj.topright;
                            another.x += 0.75 - amount;
                            another.y -= amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + _width)->adj.topright;
                            another.x += 0.25 - amount;
                            another.y -= amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it + _width)->adj.bottomleft;
                            another.x -= amount;
                            another.y += 0.25 - amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            T amount = 0.125
                                - 0.03125 * ((graph_it + _width)->adj.topright
                                             + (graph_it + _width)->adj.bottomleft);
                            vertex.x += amount;
                            vertex.y += amount;
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {left, bottom-left} is the pair with the angle closest to
                // 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                {
                    Point<T> another = vertex;
                    another.x += ( (graph_it - 1)->adj.topright
                                   + (graph_it + _width - 1)->adj.bottomright
                                   - graph_it->adj.topleft
                                   - (graph_it + _width)->adj.bottomleft )
                        * 0.03125;
                    another.y += ( (graph_it - 1)->adj.topright
                                   - (graph_it + _width - 1)->adj.bottomright
                                   + graph_it->adj.topleft
                                   - (graph_it + _width)->adj.bottomleft )
                        * 0.03125;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += amount
                        * ( (graph_it + _width - 1)->adj.bottomright
                            - (graph_it + _width)->adj.bottomleft );
                    another.y += 0.25 - amount
                        * ( (graph_it + _width - 1)->adj.bottomright
                            + (graph_it + _width)->adj.bottomleft );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += amount
                        * ( (graph_it - 1)->adj.topright
                            - graph_it->adj.topleft );
                    another.y -= 0.25 - amount
                        * ( (graph_it - 1)->adj.topright
                            + graph_it->adj.topleft );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x += amount
                        * ( (graph_it - 1)->adj.topright
                            - graph_it->adj.topleft );
                    another.y -= 0.75 - amount
                        * ( (graph_it - 1)->adj.topright
                            + graph_it->adj.topleft );
                    cells_it->vertices.push_back(another);
                }
            }
        } else if ( (graph_it + _width)->adj.left ) {
            // bottom and bottom-left are connected

            bool special = false;

            bool foreign_is_contour
                = contour_edge((graph_it - 1)->rgba,
                               (graph_it + _width - 1)->rgba);

            // the neighbor similar in 90° feature
            bool similar_neighbor_is_contour
                = contour_edge(graph_it->rgba, (graph_it - 1)->rgba);

            if ( contour_edge(graph_it->rgba, (graph_it + _width)->rgba)
                 + similar_neighbor_is_contour
                 + foreign_is_contour == 2 ) {
                vertex.smooth = !foreign_is_contour;

                if ( !vertex.smooth ) {
                    if ( similar_neighbor_is_contour ) {
                        {
                            Point<T> another = vertex;
                            T amount = 0.125
                                - 0.03125 * ((graph_it - 1)->adj.topright
                                             + (graph_it - 1)->adj.bottomleft);
                            another.x -= amount;
                            another.y -= amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - 1)->adj.bottomleft;
                            another.x -= 0.25 - amount;
                            another.y += amount;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.0625 * (graph_it - 1)->adj.topright;
                            another.x += amount;
                            another.y -= 0.25 - amount;
                            another.smooth = true;
                            cells_it->vertices.push_back(another);
                        }
                        {
                            Point<T> another = vertex;
                            T amount = 0.1875 * (graph_it - 1)->adj.topright;
                            another.x += amount;
                            another.y -= 0.75 - amount;
                            cells_it->vertices.push_back(another);
                        }
                    } else {
                        special = true;
                    }
                }
            } else {
                // {bottom, bottom-left} is the pair with the angle closest
                // to 180 degrees
                vertex.smooth = false;

                special = true;
            }

            if ( special ) {
                cells_it->vertices.push_back(vertex);
                {
                    Point<T> another = vertex;
                    T amount = 0.1875;
                    another.x += 0.75 - amount
                        * ( (graph_it + _width)->adj.topright
                            + graph_it->adj.bottomright );
                    another.y -= amount
                        * ( (graph_it + _width)->adj.topright
                            - graph_it->adj.bottomright );
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x += 0.25 - amount
                        * ( (graph_it + _width)->adj.topright
                            + graph_it->adj.bottomright );
                    another.y -= amount
                        * ( (graph_it + _width)->adj.topright
                            - graph_it->adj.bottomright );
                    another.smooth = true;
                    cells_it->vertices.push_back(another);
                }
                {
                    Point<T> another = vertex;
                    T amount = 0.0625;
                    another.x -= 0.25 - amount
                        * ( (graph_it + _width - 1)->adj.topleft
                            + (graph_it - 1)->adj.bottomleft );
                    another.y -= amount
                        * ( (graph_it + _width - 1)->adj.topleft
                            - (graph_it - 1)->adj.bottomleft );
                    cells_it->vertices.push_back(another);
                }
                {
                    T amount = 0.03125;
                    vertex.x -= amount
                        * ( (graph_it + _width)->adj.topright
                            - (graph_it + _width - 1)->adj.topleft
                            + graph_it->adj.bottomright
                            - (graph_it - 1)->adj.bottomleft );
                    vertex.y -= amount
                        * ( (graph_it + _width)->adj.topright
                            + (graph_it + _width - 1)->adj.topleft
                            - graph_it->adj.bottomright
                            - (graph_it - 1)->adj.bottomleft );
                }
            }
        } else {
            // there is a 4-color pattern, where the current node
            // won't be smooth
            vertex.smooth = false;
        }

        cells_it->vertices.push_back(vertex);
    }
}

} // namespace Tracer

#endif // LIBDEPIXELIZE_TRACER_SIMPLIFIEDVORONOI_H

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
