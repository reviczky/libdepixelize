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

#ifndef LIBDEPIXELIZE_TRACER_SPLINES_H
#define LIBDEPIXELIZE_TRACER_SPLINES_H

#include "simplifiedvoronoi.h"
#include "point.h"
#include <algorithm>

namespace Tracer {

template<typename T>
class Splines
{
public:
    struct Polygon
    {
        Polygon() {}
        Polygon(guint8 (&rgba)[4])
        {
            for ( int i = 0 ; i != 4 ; ++i )
                this->rgba[i] = rgba[i];
        }

        std::vector< Point<T> > vertices;
        guint8 rgba[4];
    };

    Splines(const SimplifiedVoronoi<T> &voronoi);

private:
    /**
     * Return true if they share an edge (more than one point).
     */
    bool _common_edge(const Polygon &polygon,
                      const typename SimplifiedVoronoi<T>::Cell &cell);

    /**
     * Return a polygon that shares a point with \p cell.
     *
     * If no such polygon is found, a empty one is created and returned.
     */
    typename std::vector<Polygon>::iterator
    _matching_polygon(const typename SimplifiedVoronoi<T>::Cell &cell);

    /*!
     * Add polygon represented by \p cell to \p polygon.
     */
    void _polygon_union(Polygon &polygon,
                        const typename SimplifiedVoronoi<T>::Cell &cell);
    /*!
     * Add polygon represented by \p points to \p polygon.
     *
     * \warning
     *  - \p points must share an edge with \p polygon
     *  - \p point's first element must be the last point of the edge shared
     *    with \p polygon
     */
    void _polygon_union(Polygon &polygon,
                        const std::vector< Point<T> > &points);

    std::vector<Polygon> _polygons;
};

inline bool same_color(const guint8 (&a)[4], const guint8 (&b)[4])
{
    return (a[0] == b[0]
            && a[1] == b[1]
            && a[2] == b[2]
            && a[3] == b[3]);
}

template<class T>
Splines<T>::Splines(const SimplifiedVoronoi<T> &voronoi)
{
    //if (!voronoi.size())
    //    return;

    // Identify visible edges
    // Need to be careful to avoid infinite loops
    // Should prefer to explore nodes from the same line, to avoid cache misses
    for ( typename SimplifiedVoronoi<T>::const_iterator it = voronoi.begin(),
              end = voronoi.end() ; it != end ; ++it ) {
        typename std::vector<Polygon>::iterator polygon
            = _matching_polygon(*it);

        assert(polygon != _polygons.end());

        _polygon_union(*polygon, *it);

        // polygon-union of both

    }

    // TODO...
    // Step 1: Export straight-lines
    // Step 2: Export BSpline curves
    // Step 3: Optimize the curves
}

template<class T>
bool Splines<T>::_common_edge(const Polygon &polygon,
                              const typename SimplifiedVoronoi<T>::Cell &cell)
{
    // It's an edge, then the points are closer together. After we find the
    // first point, there is no need for check against all points of the cell
    // a second time

    typedef typename std::vector< Point<T> >::const_iterator iterator;
    
    for (  iterator it = polygon.vertices.begin(), end = polygon.vertices.end()
               ; it != end ; ++it ) {
        const iterator cell_points_begin = cell.vertices.begin();
        const iterator cell_points_end = --cell.vertices.end();

        iterator cell_points_it
            = std::find(cell_points_begin, cell_points_end, *it);

        if ( cell_points_it == cell_points_end )
            return false;

        ++it;

        return (*it == *(cell_points_it + 1))
            || (cell_points_it == cell_points_begin
                && *it == *cell_points_end);
    }

    return false;
}

template<class T>
typename std::vector<typename Splines<T>::Polygon>::iterator
Splines<T>::_matching_polygon(const typename SimplifiedVoronoi<T>::Cell &cell)
{
    for ( typename std::vector<Polygon>::iterator it = _polygons.begin(),
              end = _polygons.end() ; it != end ; ++it ) {
        if ( same_color(it->rgba, cell.rgba) ) {
            if ( _common_edge(*it, cell) )
                return it;
        }
    }

    return _polygons.insert(_polygons.end(), Polygon());
}

template<class T>
inline void
Splines<T>::_polygon_union(Polygon &polygon,
                           const typename SimplifiedVoronoi<T>::Cell &cell)
{
    if ( !polygon.vertices.size() ) {
        std::copy(cell.vertices.begin(), cell.vertices.end(),
                  polygon.vertices.end());
        return;
    }

    /*typedef typename std::vector< Point<T> >::iterator iterator;
    typedef typename std::vector< Point<T> >::const_iterator const_iterator;

    for (  iterator it = polygon.vertices.begin(), end = polygon.vertices.end()
               ; it != end ; ++it ) {
        const iterator cell_points_begin = cell.vertices.begin();
        const iterator cell_points_end = --cell.vertices.end();

        iterator cell_points_it
            = std::find(cell_points_begin, cell_points_end, *it);

        if ( cell_points_it == cell_points_end )
            return false;

        ++it;

        return (*it == *(cell_points_it + 1))
            || (cell_points_it == cell_points_begin
                && *it == *cell_points_end);
    }*/
}

template<class T>
inline void Splines<T>::_polygon_union(Polygon &polygon,
                                       const std::vector< Point<T> > &points)
{
    // I stopped here
}

} // namespace Tracer

#endif // LIBDEPIXELIZE_TRACER_SPLINES_H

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
