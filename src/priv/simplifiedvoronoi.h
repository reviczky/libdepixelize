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

namespace Tracer {

template<typename T>
class SimplifiedVoronoi
{
public:
    struct Point
    {
        Point() {}
        Point(T x, T y) : x(x), y(y) {}
        Point(T x, T y, bool smooth) : smooth(smooth), x(x), y(y) {}

        Point operator+(const Point &rhs)
        {
            return Point(x + rhs.x, y + rhs.y);
        }

        static Point adjust(const Point &p, T dx, T dy, bool smooth)
        {
            return Point(p.x + dx, p.y + dy, smooth);
        }

        /**
         * Value is only accurate if edge is visible.
         *
         * This decision was made because invisible edges will disappear
         * during polygon-union, the next phase of Kopf-Lischinski.
         */
        bool smooth;

        T x, y;
    };

    struct Cell
    {
        // There may not exist more than 8 vertices per cell and a
        // "small vector optimization" could improve the performance
        // by avoiding memory fragmentation. Serious testing is needed.
        std::vector<Point> vertices;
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
    static Point _midpoint(const Point &p1, const Point p2)
    {
        return Point((p1.x + p2.x) / 2, (p1.y + p2.y) / 2);
    }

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

                // The order of the vertices matters and must be filled
                // clockwise or counter-clockwise
                // Top-left
                if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                         (graph_it - _width - 1)) ) {
                    // this and top-left are connected

                    Point borderMid = _midpoint(Point(j, i),
                                                Point(j - 1, i - 1));
                    Point vertices[2] = {
                        _midpoint(borderMid, Point(j - 1, i)),
                        _midpoint(borderMid, Point(j, i - 1))
                    };
                    for ( int k = 0 ; k != 2 ; ++k ) {
                        Point vertex = Point::adjust(vertices[k], .5, .5, true);
                        cells_it->vertices.push_back(vertex);
                    }
                } else if ( (graph_it - 1)->adj
                            .count(const_cast<PixelGraph::Node*>
                                   (graph_it - _width)) ) {
                    // left and top are connected

                    Point vertex = _midpoint(_midpoint(Point(j, i),
                                                       Point(j - 1, i - 1)),
                                             Point(j, i));
                    cells_it->vertices
                        .push_back(Point::adjust(vertex, .5, .5, true));
                } else {
                    // Connections don't affect the shape of this squared-like
                    // pixel

                    Point vertex = _midpoint(Point(j, i), Point(j - 1, i - 1));
                    cells_it->vertices.push_back(vertex + Point(.5, .5));
                }

                // Top-right
                if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                         (graph_it - _width + 1)) ) {
                    // this and bottom-right are connected

                    Point borderMid = _midpoint(Point(j, i),
                                                Point(j + 1, i - 1));
                    Point vertices[2] = {
                        _midpoint(borderMid, Point(j, i - 1)),
                        _midpoint(borderMid, Point(j + 1, i))
                    };
                    for ( int k = 0 ; k != 2 ; ++k ) {
                        Point vertex = Point::adjust(vertices[k], .5, .5, true);
                        cells_it->vertices.push_back(vertex);
                    }
                } else if ( (graph_it + 1)->adj
                            .count(const_cast<PixelGraph::Node*>
                                   (graph_it - _width)) ) {
                    // right and top are connected

                    Point vertex = _midpoint(_midpoint(Point(j, i),
                                                       Point(j + 1, i - 1)),
                                             Point(j, i));
                    cells_it->vertices
                        .push_back(Point::adjust(vertex, .5, .5, true));
                } else {
                    // Connections don't affect the shape of this squared-like
                    // pixel

                    Point vertex = _midpoint(Point(j, i), Point(j + 1, i - 1));
                    cells_it->vertices.push_back(vertex + Point(.5, .5));
                }

                // Bottom-right
                if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                         (graph_it + _width + 1)) ) {
                    // this and bottom-right are connected

                    Point borderMid = _midpoint(Point(j, i),
                                                Point(j + 1, i + 1));
                    Point vertices[2] = {
                        _midpoint(borderMid, Point(j + 1, i)),
                        _midpoint(borderMid, Point(j, i + 1))
                    };
                    for ( int k = 0 ; k != 2 ; ++k ) {
                        Point vertex = Point::adjust(vertices[k], .5, .5, true);
                        cells_it->vertices.push_back(vertex);
                    }
                } else if ( (graph_it + 1)->adj
                            .count(const_cast<PixelGraph::Node*>
                                   (graph_it + _width)) ) {
                    // right and bottom are connected

                    Point vertex = _midpoint(_midpoint(Point(j, i),
                                                       Point(j + 1, i + 1)),
                                             Point(j, i));
                    cells_it->vertices
                        .push_back(Point::adjust(vertex, .5, .5, true));
                } else {
                    // Connections don't affect the shape of this squared-like
                    // pixel

                    Point vertex = _midpoint(Point(j, i), Point(j + 1, i + 1));
                    cells_it->vertices.push_back(vertex + Point(.5, .5));
                }

                // Bottom-left
                if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                         (graph_it + _width - 1)) ) {
                    // this and bottom-left are connected

                    Point borderMid = _midpoint(Point(j, i),
                                                Point(j - 1, i + 1));
                    Point vertices[2] = {
                        _midpoint(borderMid, Point(j, i + 1)),
                        _midpoint(borderMid, Point(j - 1, i))
                    };
                    for ( int k = 0 ; k != 2 ; ++k ) {
                        Point vertex = Point::adjust(vertices[k], .5, .5, true);
                        cells_it->vertices.push_back(vertex);
                    }
                } else if ( (graph_it - 1)->adj
                            .count(const_cast<PixelGraph::Node*>
                                   (graph_it + _width)) ) {
                    // left and bottom are connected

                    Point vertex = _midpoint(_midpoint(Point(j, i),
                                                       Point(j - 1, i + 1)),
                                             Point(j, i));
                    cells_it->vertices
                        .push_back(Point::adjust(vertex, .5, .5, true));
                } else {
                    // Connections don't affect the shape of this squared-like
                    // pixel

                    Point vertex = _midpoint(Point(j, i), Point(j - 1, i + 1));
                    cells_it->vertices.push_back(vertex + Point(.5, .5));
                }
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
            cells_it->vertices.push_back(Point(i, 0));

            // Top-right
            cells_it->vertices.push_back(Point(i + 1, 0));

            // Bottom-right
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it + _width + 1)) ) {
                // this and bottom-right are connected

                Point borderMid = _midpoint(Point(i, 0),
                                            Point(i + 1, 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(i + 1, 0)),
                    _midpoint(borderMid, Point(i, 1))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it + 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it + _width)) ) {
                // right and bottom are connected

                Point vertex = _midpoint(_midpoint(Point(i, 0),
                                                   Point(i + 1, 1)),
                                         Point(i, 0));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(i, 0), Point(i + 1, 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            // Bottom-left
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it + _width - 1)) ) {
                // this and bottom-left are connected

                Point borderMid = _midpoint(Point(i, 0),
                                            Point(i - 1, 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(i, 1)),
                    _midpoint(borderMid, Point(i - 1, 0))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it - 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it + _width)) ) {
                // left and bottom are connected

                Point vertex = _midpoint(_midpoint(Point(i, 0),
                                                   Point(i - 1, 1)),
                                         Point(i, 0));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(i, 0), Point(i - 1, 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }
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
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it - _width - 1)) ) {
                // this and top-left are connected

                Point borderMid = _midpoint(Point(i, _height - 1),
                                            Point(i - 1, _height - 2));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(i - 1, _height - 1)),
                    _midpoint(borderMid, Point(i, _height - 2))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it - 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it - _width)) ) {
                // left and top are connected

                Point vertex = _midpoint(_midpoint(Point(i, _height - 1),
                                                   Point(i - 1, _height - 2)),
                                         Point(i, _height - 1));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(i, _height - 1),
                                         Point(i - 1, _height - 2));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            // Top-right
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it - _width + 1)) ) {
                // this and bottom-right are connected

                Point borderMid = _midpoint(Point(i, _height - 1),
                                            Point(i + 1, _height - 2));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(i, _height - 2)),
                    _midpoint(borderMid, Point(i + 1, _height - 1))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it + 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it - _width)) ) {
                // right and top are connected

                Point vertex = _midpoint(_midpoint(Point(i, _height - 1),
                                                   Point(i + 1, _height - 2)),
                                         Point(i, _height - 1));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(i, _height - 1),
                                         Point(i + 1, _height - 2));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            // Bottom-right
            cells_it->vertices.push_back(Point(i + 1, _height));

            // Bottom-left
            cells_it->vertices.push_back(Point(i, _height));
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
            cells_it->vertices.push_back(Point(0, i));

            // Top-right
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it - _width + 1)) ) {
                // this and bottom-right are connected

                Point borderMid = _midpoint(Point(0, i),
                                            Point(1, i - 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(0, i - 1)),
                    _midpoint(borderMid, Point(1, i))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it + 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it - _width)) ) {
                // right and top are connected

                Point vertex = _midpoint(_midpoint(Point(0, i),
                                                   Point(1, i - 1)),
                                         Point(0, i));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(0, i), Point(1, i - 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            // Bottom-right
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it + _width + 1)) ) {
                // this and bottom-right are connected

                Point borderMid = _midpoint(Point(0, i),
                                            Point(1, i + 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(1, i)),
                    _midpoint(borderMid, Point(0, i + 1))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it + 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it + _width)) ) {
                // right and bottom are connected

                Point vertex = _midpoint(_midpoint(Point(0, i),
                                                   Point(1, i + 1)),
                                         Point(0, i));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(0, i), Point(1, i + 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            // Bottom-left
            cells_it->vertices.push_back(Point(0, i + 1));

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
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it - _width - 1)) ) {
                // this and top-left are connected

                Point borderMid = _midpoint(Point(_width - 1, i),
                                            Point(_width - 2, i - 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(_width - 2, i)),
                    _midpoint(borderMid, Point(_width - 1, i - 1))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it - 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it - _width)) ) {
                // left and top are connected

                Point vertex = _midpoint(_midpoint(Point(_width - 1, i),
                                                   Point(_width - 2, i - 1)),
                                         Point(_width - 1, i));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(_width - 1, i),
                                         Point(_width - 2, i - 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            // Top-right
            cells_it->vertices.push_back(Point(_width, i));

            // Bottom-right
            cells_it->vertices.push_back(Point(_width, i + 1));

            // Bottom-left
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it + _width - 1)) ) {
                // this and bottom-left are connected

                Point borderMid = _midpoint(Point(_width - 1, i),
                                            Point(_width - 2, i + 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(_width - 1, i + 1)),
                    _midpoint(borderMid, Point(_width - 2, i))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it - 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it + _width)) ) {
                // left and bottom are connected

                Point vertex = _midpoint(_midpoint(Point(_width - 1, i),
                                                   Point(_width - 2, i + 1)),
                                         Point(_width - 1, i));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(_width - 1, i),
                                         Point(_width - 2, i + 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }

            graph_it += _width;
            cells_it += _width;
        }
    }

    //  ...and the 4 corner nodes
    {
        const PixelGraph::Node *graph_it = &*graph.begin();
        Cell *cells_it = &_cells.front();

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        cells_it->vertices.push_back(Point(0, 0));

        // Top-right
        cells_it->vertices.push_back(Point(1, 0));

        // Bottom-right
        if ( _width > 1 && _height > 1 ) {
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it + _width + 1)) ) {
                // this and bottom-right are connected

                Point borderMid = _midpoint(Point(0, 0), Point(1, 1));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(1, 0)),
                    _midpoint(borderMid, Point(0, 1))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    cells_it->vertices
                        .push_back(Point::adjust(vertices[k], .5, .5, true));
                }
            } else if ( (graph_it + 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it + _width)) ) {
                // right and bottom are connected

                Point vertex = _midpoint(_midpoint(Point(0, 0),
                                                   Point(1, 1)),
                                         Point(0, 0));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(0, 0), Point(1, 1));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }
        } else {
            cells_it->vertices.push_back(Point(1, 1));
        }

        // Bottom-left
        cells_it->vertices.push_back(Point(0, 1));
    }

    if ( _width > 1 ) {
        const PixelGraph::Node *graph_it = &*graph.begin() + _width - 1;
        Cell *cells_it = &_cells.front() + _width - 1;

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        cells_it->vertices.push_back(Point(_width - 1, 0));

        // Top-right
        cells_it->vertices.push_back(Point(_width, 0));

        // Bottom-right
        cells_it->vertices.push_back(Point(_width, 1));

        // Bottom-left
        if ( _height > 1 ) {
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it + _width - 1)) ) {
                    // this and bottom-left are connected

                    Point borderMid = _midpoint(Point(_width - 1, 0),
                                                Point(_width - 2, 1));
                    Point vertices[2] = {
                        _midpoint(borderMid, Point(_width - 1, 1)),
                        _midpoint(borderMid, Point(_width - 2, 0))
                    };
                    for ( int k = 0 ; k != 2 ; ++k ) {
                        Point vertex = Point::adjust(vertices[k], .5, .5, true);
                        cells_it->vertices.push_back(vertex);
                    }
                } else if ( (graph_it - 1)->adj
                            .count(const_cast<PixelGraph::Node*>
                                   (graph_it + _width)) ) {
                    // left and bottom are connected

                    Point vertex = _midpoint(_midpoint(Point(_width - 1, 0),
                                                       Point(_width - 2, 1)),
                                             Point(_width - 1, 0));
                    cells_it->vertices
                        .push_back(Point::adjust(vertex, .5, .5, true));
                } else {
                    // Connections don't affect the shape of this squared-like
                    // pixel

                    Point vertex = _midpoint(Point(_width - 1, 0),
                                             Point(_width - 2, 1));
                    cells_it->vertices.push_back(vertex + Point(.5, .5));
                }
        } else {
            cells_it->vertices.push_back(Point(_width - 1, 1));
        }
    }

    if ( _height > 1 ) {
        const PixelGraph::Node *graph_it
            = &*graph.begin() + (_height - 1) * _width;
        Cell *cells_it = &_cells.front() + (_height - 1) * _width;

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        cells_it->vertices.push_back(Point(0, _height - 1));

        // Top-right
        if ( _width > 1) {
            if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                     (graph_it - _width + 1)) ) {
                // this and bottom-right are connected

                Point borderMid = _midpoint(Point(0, _height - 1),
                                            Point(1, _height - 2));
                Point vertices[2] = {
                    _midpoint(borderMid, Point(0, _height - 2)),
                    _midpoint(borderMid, Point(1, _height - 1))
                };
                for ( int k = 0 ; k != 2 ; ++k ) {
                    Point vertex = Point::adjust(vertices[k], .5, .5, true);
                    cells_it->vertices.push_back(vertex);
                }
            } else if ( (graph_it + 1)->adj
                        .count(const_cast<PixelGraph::Node*>
                               (graph_it - _width)) ) {
                // right and top are connected

                Point vertex = _midpoint(_midpoint(Point(0, _height - 1),
                                                   Point(1, _height - 2)),
                                         Point(0, _height - 1));
                cells_it->vertices
                    .push_back(Point::adjust(vertex, .5, .5, true));
            } else {
                // Connections don't affect the shape of this squared-like
                // pixel

                Point vertex = _midpoint(Point(0, _height - 1),
                                         Point(1, _height - 2));
                cells_it->vertices.push_back(vertex + Point(.5, .5));
            }
        } else {
            cells_it->vertices.push_back(Point(1, _height - 1));
        }

        // Bottom-right
        cells_it->vertices.push_back(Point(1, _height));

        // Bottom-left
        cells_it->vertices.push_back(Point(0, _height));
    }

    if ( _width > 1 && _height > 1 ) {
        const PixelGraph::Node *graph_it
            = &*graph.begin() + _height * _width - 1;
        Cell *cells_it = &_cells.front() + _height * _width - 1;

        for ( int i = 0 ; i != 4 ; ++i )
            cells_it->rgba[i] = graph_it->rgba[i];

        // Top-left
        if ( graph_it->adj.count(const_cast<PixelGraph::Node*>
                                 (graph_it - _width - 1)) ) {
            // this and top-left are connected

            Point borderMid = _midpoint(Point(_width - 1, _height - 1),
                                        Point(_width - 2, _height - 2));
            Point vertices[2] = {
                _midpoint(borderMid, Point(_width - 2, _height - 1)),
                _midpoint(borderMid, Point(_width - 1, _height - 2))
            };
            for ( int k = 0 ; k != 2 ; ++k ) {
                Point vertex = Point::adjust(vertices[k], .5, .5, true);
                cells_it->vertices.push_back(vertex);
            }
        } else if ( (graph_it - 1)->adj
                    .count(const_cast<PixelGraph::Node*>
                           (graph_it - _width)) ) {
            // left and top are connected

            Point vertex = _midpoint(_midpoint(Point(_width - 1, _height - 1),
                                               Point(_width - 2, _height - 2)),
                                     Point(_width - 1, _height - 1));
            cells_it->vertices
                .push_back(Point::adjust(vertex, .5, .5, true));
        } else {
            // Connections don't affect the shape of this squared-like
            // pixel

            Point vertex = _midpoint(Point(_width - 1, _height - 1),
                                     Point(_width - 2, _height - 2));
            cells_it->vertices.push_back(vertex + Point(.5, .5));
        }

        // Top-right
        cells_it->vertices.push_back(Point(_width, _height - 1));

        // Bottom-right
        cells_it->vertices.push_back(Point(_width, _height));

        // Bottom-left
        cells_it->vertices.push_back(Point(_width - 1, _height));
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
