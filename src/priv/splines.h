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

namespace Tracer {

template<typename T>
bool collinear(Point<T> a, Point<T> b, Point<T> c)
{
    T dx[] = {
        c.x - b.x,
        b.x - a.x
    };
    T dy[] = {
        c.y - b.y,
        b.y - a.y
    };
    /*
     * Compilers can optimize dead code and we don't have C++11's std::true_type
     * to separate implementations.
     */
    if ( std::numeric_limits<T>::has_infinity ) {
        T m[] = {
            dy[0] / dx[0],
            dy[1] / dx[1]
        };

        for ( int i = 0 ; i != 2 ; ++i ) {
            if ( m[i] == - std::numeric_limits<T>::infinity() )
                m[i] = std::numeric_limits<T>::infinity();
        }

        return m[0] == m[1];
    } else {
        T m[] = {
            dy[0] / dx[0],
            dy[1] / dx[1]
        };

        if ( dx[0] == 0 || dx[1] == 0 ) {
            for ( int i = 0 ; i != 2 ; ++i )
                m[i] = dx[i] / dy[i];
        }

        return m[0] == m[1];
    }
}

template<class T>
Geom::Point to_geom_point(Point<T> p)
{
    return Geom::Point(p.x, p.y);
}

inline
Geom::Coord smoothness_energy(Geom::Point a, Geom::Point b, Geom::Point c)
{
    using Geom::Coord;
    using Geom::X;
    using Geom::Y;

    /*Geom::Point p[] = {
        a,
        b,
        c
    };*/
    Geom::QuadraticBezier p = Geom::QuadraticBezier(a, b, c).subdivide(.5)
        .first;

    Curvature cur(p[0], p[1], p[2]);
    //Curvature cur(a, b, c);

    return integral(cur, 0.8, 1.2, 8);

    /*Coord m0 = (p[1][Y] - p[0][Y]) / (p[1][X] - p[0][X]);
    Coord m1 = - 1 / m0;
    Coord x = (p[2][Y] - p[0][Y] + p[0][X] * m0 + p[2][X] * - m1) / (m0 - m1);
    Coord y = m0 * (x-p[0][X]) + p[0][Y];
    Coord h = distance(Geom::Point(x, y), p[2]);

    Coord a_ = distance(p[0], p[1]);

    Coord k = h / (2 * a_ * a_);

    return k;*/

    /*Coord sides[] = {
        sqrt(pow(b[X] - a[X], 2) + pow(b[Y] - a[Y], 2)),
        sqrt(pow(c[X] - b[X], 2) + pow(c[Y] - b[Y], 2)),
        sqrt(pow(c[X] - a[X], 2) + pow(c[Y] - a[Y], 2))
    };

    // The semiperimeter
    Coord s = (sides[0] + sides[1] + sides[2]) / 2;

    Coord circumradius = (sides[0] * sides[1] * sides[2])
        / (4 * sqrt(s * (sides[0] + sides[1] - s) * (sides[0] + sides[2] - s)
                    * (sides[1] + sides[2] - s)));

    return circumradius;*/

    /*Geom::Coord det = a[X] * b[Y] + a[Y] * c[X] + b[X] * c[Y]
        - a[X] * c[Y] - a[Y] * b[X] - b[Y] * c[X];

    return det / 2;*/
}

inline
Geom::Coord positional_energy(Geom::Point guess, Geom::Point initial)
{
    using Geom::X;
    using Geom::Y;
    using std::pow;

    return pow(pow(guess[X] - initial[X], 2)
               + pow(guess[Y] - initial[Y], 2), 2);
}

/**
 * \p curve **MUST** be a quadratic Bézier curve or a line segment
 */
inline
Geom::Point second_point(Geom::Curve const &curve)
{
    typedef Geom::LineSegment Line;
    typedef Geom::QuadraticBezier Quad;

    Quad const *q = dynamic_cast<Quad const*>(&curve);
    if ( q ) {
        return (*q)[1];
    } else {
        Line const &l = *static_cast<Line const*>(&curve);
        return l[1];
    }
}

/**
 * \p curve **MUST** be a quadratic Bézier curve or a line segment
 */
inline
Geom::Point rsecond_point(Geom::Curve const &curve)
{
    typedef Geom::LineSegment Line;
    typedef Geom::QuadraticBezier Quad;

    Quad const *q = dynamic_cast<Quad const*>(&curve);
    if ( q ) {
        return (*q)[1];
    } else {
        Line const &l = *static_cast<Line const*>(&curve);
        return l[0];
    }
}

/**
 * The path **MUST** contain only quadratic Bézier and line segments.
 */
inline
Geom::Point third_point(Geom::Path::iterator it)
{
    Geom::QuadraticBezier const *q
        = dynamic_cast<Geom::QuadraticBezier const*>(&*it);

    if ( q )
        return (*q)[2];
    else
        return second_point(*++it);
}

/**
 * This function will help you if you want to replace the curve pointed by \p it
 * with curve \p c. This function will do this AND will update the initial point
 * of the next element to be equal to the final point of \p c.
 *
 * The path **MUST** contain only quadratic Bézier and line segments. Also,
 * (\p it + 1) **MUST** be in the [begin, end) range.
 */
inline
void replace(Geom::Path &path, Geom::Path::iterator it, Geom::Curve const &c)
{
    Geom::Path::iterator next = it;
    ++next;

    Geom::Path newPath(it->initialPoint());
    newPath.insert(newPath.end(), c);

    {
        // TODO: replace by auto_ptr
        boost::shared_ptr<Geom::Curve> c1(next->duplicate());
        c1->setInitial(c.finalPoint());
        newPath.insert(newPath.end(), *c1);
    }

    path.replace(it, ++next, newPath.begin(), newPath.end());
}

/*inline
Geom::Path::iterator next(Geom::Path::iterator it)
{
    return ++it;
}*/

/**
 * Kopf-Lischinski simple relaxation procedure: a random new offset position
 * within a small radius around its current location.
 *
 * The small radius is not revealed. I chose the empirically determined value of
 * 0.5. New tests can give a better value for "small". I believe this value
 * showed up because the optimization sharply penalize larger deviations.
 */
inline
Geom::Point optimization_guess(Geom::Point p)
{
    using Geom::Coord;

    // See the value explanation in the function documentation.
    Coord radius = 0.125;

    Coord d[] = {
        (Coord(std::rand()) / RAND_MAX) * radius * 2  - radius,
        (Coord(std::rand()) / RAND_MAX) * radius * 2  - radius
    };

    return p + Geom::Point(d[0], d[1]);
}

inline
Geom::Path optimize(const Geom::Path &path)
{
    using Geom::Coord;

    // Energy is <smoothness, positional>
    typedef std::pair<Coord, Coord> Energy;

    typedef std::vector<Energy> Energies;
    typedef Geom::LineSegment Line;
    typedef Geom::QuadraticBezier Quad;

    if ( !path.size() )
        return path;

    Geom::Path ret = path;
    Energies energies;

    // still may resize, but the total number of resizes may decrease
    energies.reserve(ret.size());

    // Init energies, then we can have a value to compare and optimize
    {
        {
            Coord s = smoothness_energy(ret.finalPoint(), ret.initialPoint(),
                                        second_point(ret.front()));
            energies.push_back(Energy(s, 0));
        }

        for ( Geom::Path::size_type i = 0 ; i + 1 != ret.size() ; ++i ) {
            Quad const *q = dynamic_cast<Quad const*>(&ret[i]);
            if ( q ) {
                Coord s = smoothness_energy((*q)[0], (*q)[1], (*q)[2]);
                energies.push_back(Energy(s, 0));

                s = smoothness_energy((*q)[1], (*q)[2], second_point(ret[i+1]));
                energies.push_back(Energy(s, 0));
            } else {
                /* Kopf-Lischinski algorithm only generates line segments and
                 * Quadratic Bézier curves, then a static_cast is safe here. */
                Line const &l = *static_cast<Line const*>(&ret[i]);

                Coord s = smoothness_energy(l[0], l[1], second_point(ret[i+1]));
                energies.push_back(Energy(s, 0));
            }
        }

        Quad const *q = dynamic_cast<Quad const*>(&ret.back());
        if ( q ) {
            Coord s = smoothness_energy((*q)[0], (*q)[1], (*q)[2]);
            energies.push_back(Energy(s, 0));

            s = smoothness_energy((*q)[1], (*q)[2], ret.initialPoint());
            energies.push_back(Energy(s, 0));
        } else {
            Line const &l = *static_cast<Line const*>(&ret.back());

            Coord s = smoothness_energy(l[0], l[1], ret.initialPoint());
            energies.push_back(Energy(s, 0));
        }
    }

    // TODO: move the number of iterations to a configurable function parameter
    // TODO: separate the number of iterations and the number of guesses per iteration
    const int iterations = 8;
    const int nguess_per_iteration = 4;

#define MOOT

    // Iterate over nodes and optimize each one locally
    for ( int i = 0 ; i != iterations ; ++i ) {
        /* TODO: Iteration on j could be done backwards to avoid iterator
         * invalidation, but current internal implementation of 2geom just uses
         * an index and indexes are not invalidated. It's a lame excuse and this
         * change must occur. Anyway, 2geom could have better documentation
         * about its iterators. Another final note: I don't understand why the
         * iterator is not a random access iterator given the internal
         * implementation just store an index. */
        Geom::Path::iterator j = ret.begin();
        Geom::Path::const_iterator j2 = path.begin();

        Energies::size_type k = 0;

        /* TODO: this shit is huge and the _almost_ same code is being repeated
         * three times. REFACTOR IT! */
        for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
            Geom::Point original = path.initialPoint();
            Geom::Point guess = optimization_guess(ret.initialPoint());

            Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                + energies[k+1].first + energies[energies.size()-1].first
#endif
                ;

            Energy new_e(smoothness_energy(ret.finalPoint(), guess,
                                           second_point(ret.front())),
                         positional_energy(guess, original));

            Coord new_e_next = smoothness_energy(guess,
                                                 second_point(ret.front()),
                                                 third_point(ret.begin()));

            Coord new_e_prev = smoothness_energy(rsecond_point(ret.back()),
                                                 ret.finalPoint(), guess);

            Coord new_e_value = new_e.first
#ifdef MOOT
                + new_e_next + new_e_prev
#endif
                + new_e.second;

            if ( e > new_e_value ) {
                boost::shared_ptr<Geom::Curve> c(ret.front().duplicate());
                c->setInitial(guess);
                ret.replace(ret.begin(), *c);
                energies[k] = new_e;
                energies[k+1].first = new_e_next;
                energies[energies.size()-1].first = new_e_prev;
            }
        }
        ++k;

        Geom::Point prev_prev_point = ret.finalPoint();

        for ( Geom::Path::iterator end = --ret.end() ; j != end
                  ; ++j, ++j2, ++k ) {
            Geom::Path::iterator next = j;
            ++next;

            Quad const *q = dynamic_cast<Quad const*>(&*j);
            if ( q ) {
                Quad const &original_q = *static_cast<Quad const*>(&*j2);
                Quad new_q((*q)[0], (*q)[1], (*q)[2]);

                for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
                    Geom::Point original = original_q[1];
                    Geom::Point guess = optimization_guess((*q)[1]);

                    Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                        + energies[k+1].first + energies[k-1].first
#endif
                        ;

                    Energy new_e(smoothness_energy((*q)[0], guess, (*q)[2]),
                                 positional_energy(guess, original));

                    Coord new_e_next = smoothness_energy(guess, (*q)[2],
                                                         second_point(*next));

                    Coord new_e_prev
                        = smoothness_energy(prev_prev_point, (*q)[0], guess);

                    Coord new_e_value = new_e.first
#ifdef MOOT
                        + new_e_next + new_e_prev
#endif
                        + new_e.second;

                    if ( e > new_e_value ) {
                        new_q.setPoint(1, guess);
                        ret.replace(j, new_q);
                        q = static_cast<Quad const*>(&*j);
                        energies[k] = new_e;
                        energies[k+1].first = new_e_next;
                        energies[k-1].first = new_e_prev;
                    }
                }
                ++k;

                for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
                    Geom::Point original = original_q[2];
                    Geom::Point guess = optimization_guess((*q)[2]);

                    Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                        + energies[k+1].first + energies[k-1].first
#endif
                        ;

                    Energy new_e(smoothness_energy((*q)[1], guess,
                                                   second_point(*next)),
                                 positional_energy(guess, original));

                    Coord new_e_next = smoothness_energy(guess,
                                                         second_point(*next),
                                                         third_point(next));

                    Coord new_e_prev = smoothness_energy((*q)[0], (*q)[1],
                                                         guess);

                    Coord new_e_value = new_e.first
#ifdef MOOT
                        + new_e_next + new_e_prev
#endif
                        + new_e.second;

                    if ( e > new_e_value ) {
                        new_q.setPoint(2, guess);
                        replace(ret, j, new_q);
                        q = static_cast<Quad const*>(&*j);
                        energies[k] = new_e;
                        energies[k+1].first = new_e_next;
                        energies[k-1].first = new_e_prev;
                    }
                }

                prev_prev_point = (*q)[1];
            } else {
                Line const *line = static_cast<Line const*>(&*j);
                Line const &original_line = *static_cast<Line const*>(&*j2);
                Line new_line((*line)[0], (*line)[1]);

                for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
                    Geom::Point original = original_line[1];
                    Geom::Point guess = optimization_guess((*line)[1]);

                    Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                        + energies[k+1].first + energies[k-1].first
#endif
                        ;

                    Energy new_e(smoothness_energy((*line)[0], guess,
                                                   second_point(*next)),
                                 positional_energy(guess, original));

                    Coord new_e_next = smoothness_energy(guess,
                                                         second_point(*next),
                                                         third_point(next));

                    Coord new_e_prev
                        = smoothness_energy(prev_prev_point, (*line)[0], guess);

                    Coord new_e_value = new_e.first
#ifdef MOOT
                        + new_e_next + new_e_prev
#endif
                        + new_e.second;

                    if ( e > new_e_value ) {
                        new_line.setPoint(1, guess);
                        replace(ret, j, new_line);
                        line = static_cast<Line const*>(&*j);
                        energies[k] = new_e;
                        energies[k+1].first = new_e_next;
                        energies[k-1].first = new_e_prev;
                    }
                }

                prev_prev_point = (*line)[0];
            }
        }

        {
            Geom::Path::iterator next = ret.begin();

            Quad const *q = dynamic_cast<Quad const*>(&*j);
            if ( q ) {
                Quad const &original_q = *static_cast<Quad const*>(&*j2);
                Quad new_q((*q)[0], (*q)[1], (*q)[2]);

                for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
                    Geom::Point original = original_q[1];
                    Geom::Point guess = optimization_guess((*q)[1]);

                    Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                        + energies[k+1].first + energies[k-1].first
#endif
                        ;

                    Energy new_e(smoothness_energy((*q)[0], guess, (*q)[2]),
                                 positional_energy(guess, original));

                    Coord new_e_next = smoothness_energy(guess, (*q)[2],
                                                         second_point(*next));

                    Coord new_e_prev
                        = smoothness_energy(prev_prev_point, (*q)[0], guess);

                    Coord new_e_value = new_e.first
#ifdef MOOT
                        + new_e_next + new_e_prev
#endif
                        + new_e.second;

                    if ( e > new_e_value ) {
                        new_q.setPoint(1, guess);
                        ret.replace(j, new_q);
                        q = static_cast<Quad const*>(&*j);
                        energies[k] = new_e;
                        energies[k+1].first = new_e_next;
                        energies[k-1].first = new_e_prev;
                    }
                }
                ++k;

                for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
                    Geom::Point original = original_q[2];
                    Geom::Point guess = optimization_guess((*q)[2]);

                    Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                        + energies[0].first + energies[k-1].first
#endif
                        ;

                    Energy new_e(smoothness_energy((*q)[1], guess,
                                                   next->initialPoint()),
                                 positional_energy(guess, original));

                    Coord new_e_next = smoothness_energy(guess,
                                                         next->initialPoint(),
                                                         second_point(*next));

                    Coord new_e_prev = smoothness_energy((*q)[0], (*q)[1],
                                                         guess);

                    Coord new_e_value = new_e.first
#ifdef MOOT
                        + new_e_next + new_e_prev
#endif
                        + new_e.second;

                    if ( e > new_e_value ) {
                        new_q.setPoint(2, guess);
                        ret.replace(j, new_q);
                        q = static_cast<Quad const*>(&*j);
                        energies[k] = new_e;
                        energies[0].first = new_e_next;
                        energies[k-1].first = new_e_prev;
                    }
                }
            } else {
                Line const *line = static_cast<Line const*>(&*j);
                Line const &original_line = *static_cast<Line const*>(&*j2);
                Line new_line((*line)[0], (*line)[1]);

                for ( int l = 0 ; l != nguess_per_iteration ; ++l ) {
                    Geom::Point original = original_line[1];
                    Geom::Point guess = optimization_guess((*line)[1]);

                    Coord e = energies[k].first + energies[k].second
#ifdef MOOT
                        + energies[0].first + energies[k-1].first
#endif
                        ;

                    Energy new_e(smoothness_energy((*line)[0], guess,
                                                   next->initialPoint()),
                                 positional_energy(guess, original));

                    Coord new_e_next = smoothness_energy(guess,
                                                         next->initialPoint(),
                                                         second_point(*next));

                    Coord new_e_prev
                        = smoothness_energy(prev_prev_point, (*line)[0], guess);

                    Coord new_e_value = new_e.first
#ifdef MOOT
                        + new_e_next + new_e_prev
#endif
                        + new_e.second;

                    if ( e > new_e_value ) {
                        new_line.setPoint(1, guess);
                        ret.replace(j, new_line);
                        line = static_cast<Line const*>(&*j);
                        energies[k] = new_e;
                        energies[0].first = new_e_next;
                        energies[k-1].first = new_e_prev;
                    }
                }
            }
        }
    }

    return ret;
}

template<class T>
Geom::Path worker_helper(const std::vector< Point<T> > &source, bool optimize)
{
    typedef Geom::LineSegment Line;
    typedef Geom::QuadraticBezier Quad;
    typedef typename std::vector< Point<T> >::const_iterator iterator;

    iterator it = source.begin();
    const iterator end = --source.end(); // See below

    Point<T> last_inserted = it->smooth ? midpoint(source.back(), *it) : *it;
    Geom::Path ret(to_geom_point(last_inserted));

    if ( it->smooth ) {
        Point<T> middle = (*it + *(it + 1)) / 2;
        ret.appendNew<Quad>(to_geom_point(*it), to_geom_point(middle));
    }

    Point<T> prev = *it;
    for ( ++it ; it != end ; ++it ) {
        // The reason why end must be --source.end()
        Point<T> next = *(it + 1);

        if ( collinear(prev.smooth ? midpoint(prev, *it) : prev,
                       *it,
                       next.smooth ? midpoint(*it, next) : next ) ) {
            prev = *it;
            continue;
        }

        if ( it->smooth ) {
            if ( !weakly_equal(last_inserted, midpoint(prev, *it)) )
                ret.appendNew<Line>(to_geom_point(midpoint(prev, *it)));

            last_inserted = midpoint(*it, next);
            ret.appendNew<Quad>(to_geom_point(*it),
                                to_geom_point(last_inserted));
        } else {
            if ( !weakly_equal(last_inserted, *it) ) {
                last_inserted = *it;
                ret.appendNew<Line>(to_geom_point(last_inserted));
            }
        }
        prev = *it;
    }

    {
        /*
         * This circular-like pattern creates this noisy repetitive code
         *
         * I don't know if I typed enough about lambdas in my comments
         */
        Point<T> next = source.front();

        if ( !collinear(prev.smooth ? midpoint(prev, *it) : prev,
                        *it,
                        next.smooth ? midpoint(*it, next) : next) ) {
            if ( it->smooth ) {
                if ( !weakly_equal(last_inserted, midpoint(prev, *it)) )
                    ret.appendNew<Line>(to_geom_point(midpoint(prev, *it)));

                ret.appendNew<Quad>(to_geom_point(*it),
                                    to_geom_point(midpoint(*it, next)));
            } else {
                if ( !weakly_equal(last_inserted, *it) )
                     ret.appendNew<Line>(to_geom_point(*it));
            }
        }
    }

    if ( optimize )
        return Tracer::optimize(ret);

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
