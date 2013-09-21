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

#ifndef LIBDEPIXELIZE_TRACER_SPLINES_PRIV_H
#define LIBDEPIXELIZE_TRACER_SPLINES_PRIV_H

#include "../splines.h"
#include "homogeneoussplines.h"
#include "curvature.h"
#include "integral.h"
#include <limits>
#include <cmath>

#include <iostream>

namespace Tracer {

template<class T>
Geom::Point to_geom_point(Point<T> p)
{
    return Geom::Point(p.x, p.y);
}

template<class T>
T smoothness_energy(Point<T> c0, Point<T> c1, Point<T> c2)
{
    Point<T> p0 = midpoint(c0, c1);
    Point<T> p2 = midpoint(c1, c2);
    Curvature<T> cur(p0, c1, p2);

    return std::abs(integral<T>(cur, 0, 1, 16));
}

template<class T>
T positional_energy(Point<T> guess, Point<T> initial)
{
    using std::pow;

    return pow(pow(guess.x - initial.x, 2)
               + pow(guess.y - initial.y, 2), 2);
}

/**
 * Kopf-Lischinski simple relaxation procedure: a random new offset position
 * within a small radius around its current location.
 *
 * The small radius is not revealed. I chose the empirically determined value of
 * 0.125. New tests can give a better value for "small". I believe this value
 * showed up because the optimization sharply penalize larger deviations.
 */
template<class T>
Point<T> optimization_guess(Point<T> p)
{
    // See the value explanation in the function documentation.
    T radius = 0.125;

    T d[] = {
        (T(std::rand()) / RAND_MAX) * radius * 2  - radius,
        (T(std::rand()) / RAND_MAX) * radius * 2  - radius
    };

    return p + Point<T>(d[0], d[1]);
}

template<class T>
std::vector< Point<T> > optimize(const std::vector< Point<T> > &path)
{
    typedef std::vector< Point<T> > Path;

    Path ret = path;

    /* Values chosen by test
     * TODO: make values configurable via function parameters. */
    const unsigned iterations = 4;
    const unsigned nguess_per_iteration = 4;

    for ( unsigned i = 0 ; i != iterations ; ++i ) {
        /* This iteration is not something to worry about, because the smallest
         * path has size 4. */
        for ( typename Path::size_type j = 1 ; j + 1 != ret.size() ; ++j ) {
            if ( !ret[j].visible || !ret[j].smooth )
                continue;

            if ( !ret[j+1].visible || !ret[j-1].visible )
                continue;

            for ( unsigned k = 0 ; k != nguess_per_iteration ; ++k ) {
                Point<T> guess = optimization_guess(ret[j]);

                T s = smoothness_energy(ret[j-1], guess, ret[j+1]);
                T p = positional_energy(guess, path[j]);

                T e = s + p;

                T prev_e = smoothness_energy(ret[j-1], ret[j], ret[j+1])
                    + positional_energy(ret[j], path[j]);

                if ( prev_e > e ) {
                    // We don't want to screw other metadata, then we manually
                    // assign the new coords
                    ret[j].x = guess.x;
                    ret[j].y = guess.y;
                }
            }
        }
    }

    return ret;
}

/**
 * Maybe the pass-by-value and then move idiom should be more efficient. But all
 * this is inlinable and we're not even in C++11 yet.
 */
template<class T>
Geom::Path worker_helper(const std::vector< Point<T> > &source1, bool optimize)
{
    typedef Geom::LineSegment Line;
    typedef Geom::QuadraticBezier Quad;
    typedef typename std::vector< Point<T> >::const_iterator iterator;

    std::vector< Point<T> > source;

    if ( optimize )
        source = Tracer::optimize(source1);
    else
        source = source1;

    iterator it = source.begin();
    Point<T> prev = source.back();
    Geom::Path ret(to_geom_point(midpoint(prev, *it)));

    for ( iterator end = --source.end() ; it != end ; ++it ) {
        // remove redundant points
        if ( !it->visible ) {
            prev = *it;
            continue;
        }

        if ( !prev.visible ) {
            Geom::Point middle = to_geom_point(midpoint(prev, *it));
            if ( ret.finalPoint() != middle ) {
                // All generated invisible points are straight lines
                ret.appendNew<Line>(middle);
            }
        }

        Point<T> next = *(it + 1);
        Point<T> middle = midpoint(*it, next);

        if ( !it->smooth ) {
            ret.appendNew<Line>(Geom::Point(it->x, it->y));
            ret.appendNew<Line>(Geom::Point(middle.x, middle.y));
        } else {
            ret.appendNew<Quad>(Geom::Point(it->x, it->y),
                                Geom::Point(middle.x, middle.y));
        }

        prev = *it;
    }

    if ( it->visible ) {
        if ( !prev.visible ) {
            Geom::Point middle = to_geom_point(midpoint(prev, *it));
            if ( ret.finalPoint() != middle )
                ret.appendNew<Line>(middle);
        }

        Point<T> next = source.front();
        Point<T> middle = (*it + next) / 2;

        if ( !it->smooth ) {
            ret.appendNew<Line>(Geom::Point(it->x, it->y));
            ret.appendNew<Line>(Geom::Point(middle.x, middle.y));
        } else {
            ret.appendNew<Quad>(Geom::Point(it->x, it->y),
                                Geom::Point(middle.x, middle.y));
        }
    }

    return ret;
}

/**
 * It should be used by worker threads. Convert only one object.
 */
template<class T>
void worker(const typename HomogeneousSplines<T>::Polygon &source,
            Splines::Path &dest, bool optimize)
{
    dest.pathVector.reserve(source.holes.size() + 1);

    for ( int i = 0 ; i != 4 ; ++i )
        dest.rgba[i] = source.rgba[i];

    dest.pathVector.push_back(worker_helper(source.vertices, optimize));

    for ( typename std::vector< std::vector< Point<T> > >::const_iterator
              it = source.holes.begin(), end = source.holes.end()
              ; it != end ; ++it ) {
        dest.pathVector.push_back(worker_helper(*it, optimize));
    }
}

template<typename T>
Splines::Splines(const SimplifiedVoronoi<T> &diagram) :
    _width(diagram.width()),
    _height(diagram.height())
{
    _paths.reserve(diagram.size());

    for ( typename SimplifiedVoronoi<T>::const_iterator it = diagram.begin()
              , end = diagram.end() ; it != end ; ++it ) {
        Path path;

        path.pathVector
            .push_back(Geom::Path(to_geom_point(it->vertices.front())));

        for ( typename std::vector< Point<T> >::const_iterator
                  it2 = it->vertices.begin(), end2 = it->vertices.end()
                  ; it2 != end2 ; ++it2 ) {
            path.pathVector.back()
                .appendNew<Geom::LineSegment>(Geom::Point(it2->x, it2->y));
        }

        for ( int i = 0 ; i != 4 ; ++i )
            path.rgba[i] = it->rgba[i];

        _paths.push_back(path);
    }
}

template<class T>
Splines::Splines(const HomogeneousSplines<T> &homogeneousSplines,
                 bool optimize, int nthreads) :
    _paths(homogeneousSplines.size()),
    _width(homogeneousSplines.width()),
    _height(homogeneousSplines.height())
{
    // TODO: It should be threaded
    iterator paths_it = begin();
    for ( typename HomogeneousSplines<T>::const_iterator
              it = homogeneousSplines.begin(), end = homogeneousSplines.end()
              ; it != end ; ++it, ++paths_it ) {
        worker<T>(*it, *paths_it, optimize);
    }
}

} // namespace Tracer

#endif // LIBDEPIXELIZE_TRACER_SPLINES_PRIV_H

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
