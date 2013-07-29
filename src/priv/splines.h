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
#include <utility>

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

    typedef typename std::vector<Polygon>::iterator iterator;
    typedef typename std::vector<Polygon>::const_iterator const_iterator;

    Splines(const SimplifiedVoronoi<T> &voronoi);

private:
    typedef typename SimplifiedVoronoi<T>::Cell Cell;
    typedef std::vector< Point<T> > Points;
    typedef typename SimplifiedVoronoi<T>::iterator voronoi_iter;
    typedef typename SimplifiedVoronoi<T>::const_iterator voronoi_citer;
    typedef typename Points::iterator points_iter;
    typedef typename Points::const_iterator points_citer;
    typedef std::pair<points_iter, points_iter> points_range;
    typedef std::pair<points_citer, points_citer> points_crange;

    struct CommonEdge
    {
        bool ok; //< share an edge
        points_citer polygon_begin, polygon_end;
        points_citer cell_begin, cell_end;
    };

    /**
     * Return true if they share an edge (more than one point).
     */
    CommonEdge _common_edge(const Polygon &polygon, const Cell &cell);

    /**
     * Return a polygon that shares a point with \p cell.
     *
     * If no such polygon is found, a empty one is created and returned.
     */
    iterator _matching_polygon(const Cell &cell);

    /*!
     * Add polygon represented by \p cell to \p polygon.
     */
    void _polygon_union(Polygon &polygon, const Cell &cell);
    /*!
     * Add polygon represented by \p points to \p polygon.
     *
     * \warning
     *  - \p points must share an edge with \p polygon
     *  - \p point's first element must be the last point of the edge shared
     *    with \p polygon
     */
    void _polygon_union(Polygon &polygon, const Points &points);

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
    for ( voronoi_citer it = voronoi.begin(), end = voronoi.end()
              ; it != end ; ++it ) {
        iterator polygon = _matching_polygon(*it);

        assert(polygon != _polygons.end());

        _polygon_union(*polygon, *it);

        // polygon-union of both

    }

    // TODO...
    // Step 1: Export straight-lines
    // Step 2: Export BSpline curves
    // Step 3: Optimize the curves
}

// it can infinite loop if points of both entities are equal,
// but this shouldn't happen if user has only access to Kopf2011 interface
template<class T>
typename Splines<T>::CommonEdge Splines<T>::_common_edge(const Polygon &polygon,
                                                         const Cell &cell)
{
    // It's an edge, then the points are closer together. After we find the
    // first point, there is no need for check against all points of the cell
    // a second time

    const points_citer polygon_begin = polygon.vertices.begin();
    const points_citer polygon_end = polygon.vertices.end();

    const points_citer cell_begin = cell.vertices.begin();
    const points_citer cell_end = cell.vertices.end();

    for ( points_citer it = polygon_begin ; it != polygon_end ; ++it ) {
        points_citer cell_it = std::find(cell_begin, cell_end - 1, *it);

        if ( cell_it == cell_end - 1 )
            continue;

        points_citer polygon_common_edge_begin = it;
        points_citer polygon_common_edge_end = it;

        points_citer cell_common_edge_begin = cell_it;
        points_citer cell_common_edge_end = cell_it;

        // iterate until find the beginning of the common edge range
        while ( *polygon_common_edge_begin == *cell_common_edge_begin ) {
            if ( polygon_common_edge_begin == polygon_begin )
                polygon_common_edge_begin = polygon_end - 1;
            else
                --polygon_common_edge_begin;

            if ( cell_common_edge_begin == cell_begin )
                cell_common_edge_begin = cell_end - 1;
            else
                --cell_common_edge_begin;
        }

        // fix range's beginning
        ++polygon_common_edge_begin;
        if ( polygon_common_edge_begin == polygon_end )
            polygon_common_edge_begin = polygon_begin;

        ++cell_common_edge_begin;
        if ( cell_common_edge_begin == cell_end )
            cell_common_edge_begin = cell_begin;

        // find the end of the common edge range
        while ( *polygon_common_edge_end == *cell_common_edge_end ) {
            ++polygon_common_edge_end;
            if ( polygon_common_edge_end == polygon_end )
                polygon_common_edge_end = polygon_begin;

            ++cell_common_edge_end;
            if ( cell_common_edge_end == cell_end )
                cell_common_edge_end = cell_end;
        }

        // fix range's end
        if ( polygon_common_edge_end == polygon_begin )
            polygon_common_edge_end = polygon_end - 1;
        else
            --polygon_common_edge_end;

        if ( cell_common_edge_end == cell_begin )
            cell_common_edge_end = cell_end - 1;
        else
            --cell_common_edge_end;

        CommonEdge ret;

        // if more than one point in common
        ret.ok = polygon_common_edge_begin != polygon_common_edge_end;

        ret.polygon_begin = polygon_common_edge_begin;
        ret.polygon_end = polygon_common_edge_end;
        ret.cell_begin = cell_common_edge_begin;
        ret.cell_end = cell_common_edge_end;

        return ret;
    }

    CommonEdge ret;
    ret.ok = false;
    return ret;
}

template<class T>
typename Splines<T>::iterator Splines<T>::_matching_polygon(const Cell &cell)
{
    for ( iterator it = _polygons.begin(), end = _polygons.end()
              ; it != end ; ++it ) {
        if ( same_color(it->rgba, cell.rgba) ) {
            if ( _common_edge(*it, cell).ok )
                return it;
        }
    }

    return _polygons.insert(_polygons.end(), Polygon());
}

template<class T>
inline void Splines<T>::_polygon_union(Polygon &polygon, const Cell &cell)
{
    /* find polygon
    typename std::vector<Polygon>::iterator polygon_it = _polygons.begin();
    for ( typename std::vector<Polygon>::iterator end = _polygons.end()
              ; polygon_it != end ; ++polygon_it ) {
        if ( same_color(it->rgba, cell.rgba) )
            break;
    }*/

    if ( !polygon.vertices.size() ) {
        std::copy(cell.vertices.begin(), cell.vertices.end(),
                  polygon.vertices.end());
        return;
    }

    /* TODO: find the polygon
    Polygon &polygon;*/

    // TODO
}

template<class T>
inline void Splines<T>::_polygon_union(Polygon &polygon, const Points &points)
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
