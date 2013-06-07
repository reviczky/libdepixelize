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

#ifndef LIBDEPIXELIZE_TRACER_PIXELGRAPH_H
#define LIBDEPIXELIZE_TRACER_PIXELGRAPH_H

#include <gdkmm/pixbuf.h>
#include <vector>
#include <set>
#include <cassert>

namespace Tracer {

class PixelGraph
{
public:
    class Node
    {
    public:
        guint8 rgba[4];
        // Nodes pointing from this
        std::set<Node*> adj;
    };

    typedef std::vector<Node>::iterator iterator;
    typedef std::vector<Node>::const_iterator const_iterator;
    typedef std::vector<Node>::reverse_iterator reverse_iterator;
    typedef std::vector<Node>::const_reverse_iterator const_reverse_iterator;

    class ColumnView
    {
    public:
        ColumnView(std::vector<Node> &nodes, int width, int column) :
            _nodes(nodes), _width(width), _column(column)
        {}

        Node &operator[](int line);

    private:
        std::vector<Node> &_nodes;
        const int _width;
        const int _column;
    };

    PixelGraph(Glib::RefPtr<Gdk::Pixbuf> pixbuf);

    /**
     * It'll let you access the nodes using the syntax:
     *
     *     graph[x][y]
     *
     * Where x is the column and y is the line.
     */
    ColumnView operator[](int column);

    int width() const;
    int height() const;

    // Iterators
    iterator begin()
    {
        return _nodes.begin();
    }

    const_iterator begin() const
    {
        return _nodes.begin();
    }

    iterator end()
    {
        return _nodes.end();
    }

    const_iterator end() const
    {
        return _nodes.end();
    }

    reverse_iterator rbegin()
    {
        return _nodes.rbegin();
    }

    const_reverse_iterator rbegin() const
    {
        return _nodes.rbegin();
    }

    reverse_iterator rend()
    {
        return _nodes.rend();
    }

    const_reverse_iterator rend() const
    {
        return _nodes.rend();
    }

    // Algorithms
    void connectAllNeighbors();

private:
    PixelGraph(const PixelGraph&);

    /**
     * North node
     */
    Node *node_n(Node *n)
    {
        return n - _width;
    }

    /**
     * South node
     */
    Node *node_s(Node *n)
    {
        return n + _width;
    }

    /**
     * West node
     */
    Node *node_w(Node *n)
    {
        return n - 1;
    }

    /**
     * East node
     */
    Node *node_e(Node *n)
    {
        return n + 1;
    }

    /**
     * Northwest
     */
    Node *node_nw(Node *n)
    {
        return n - _width - 1;
    }

    /**
     * Northeast
     */
    Node *node_ne(Node *n)
    {
        return n - _width + 1;
    }

    /**
     * Southwest
     */
    Node *node_sw(Node *n)
    {
        return n + _width - 1;
    }

    /**
     * Southeast
     */
    Node *node_se(Node *n)
    {
        return n + _width + 1;
    }

    int _width;
    int _height;

    // The data representation follows the image data pattern from gdk-pixbuf.
    //
    // Quoting:
    // "Image data in a pixbuf is stored in memory in uncompressed, packed
    // format. Rows in the image are stored top to bottom, and in each row
    // pixels are stored from left to right. There may be padding at the end of
    // a row."
    //
    // Differently, _nodes don't put padding among rows.
    std::vector<Node> _nodes;
};

inline PixelGraph::PixelGraph(Glib::RefPtr<Gdk::Pixbuf> pixbuf) :
    _width(pixbuf->get_width()),
    _height(pixbuf->get_height()),
    _nodes(size_t(_width) * _height)
{
    if ( !_width || !_height )
        return;

    // Initialize the graph using the pixels' color data
    guint8 *pixels = pixbuf->get_pixels();
    Node *dest = &_nodes[0];
    const int n_channels = pixbuf->get_n_channels();
    const int rowpadding = pixbuf->get_rowstride() - _width * n_channels;

    if ( n_channels == 4 ) {
        for ( int i = 0 ; i != _height ; ++i ) {
            for ( int j = 0 ; j != _width ; ++j ) {
                for ( int k = 0 ; k != 4 ; ++k )
                    dest->rgba[k] = pixels[k];
                pixels += n_channels;
                ++dest;
            }
            pixels += rowpadding;
        }
    } else {
        assert(n_channels == 3);
        for ( int i = 0 ; i != _height ; ++i ) {
            for ( int j = 0 ; j != _width ; ++j ) {
                for ( int k = 0 ; k != 3 ; ++k )
                    dest->rgba[k] = pixels[k];
                dest->rgba[3] = '\xFF';
                pixels += n_channels;
                ++dest;
            }
            pixels += rowpadding;
        }
    }
}

inline PixelGraph::ColumnView PixelGraph::operator[](int column)
{
    return ColumnView(_nodes, _width, column);
}

inline int PixelGraph::width() const
{
    return _width;
}

inline int PixelGraph::height() const
{
    return _height;
}

inline void PixelGraph::connectAllNeighbors()
{
    //  ...the "center" nodes first...
    if ( _width > 2 && _height > 2 ) {
        Node *it = &((*this)[1][1]);
        for ( int i = 1 ; i != _height - 1 ; ++i ) {
            for ( int j = 1 ; j != _width - 1 ; ++j ) {
                Node *const neighbors[8] = {
                    node_n(it),
                    node_s(it),
                    node_w(it),
                    node_e(it),
                    node_nw(it),
                    node_ne(it),
                    node_sw(it),
                    node_se(it)
                };

                for ( int k = 0 ; k != 8 ; ++k )
                    it->adj.insert(neighbors[k]);

                it = node_e(it);
            }
            // After the previous loop, 'it' is poiting to the last node from
            // the row.
            // Go south, then first node in the row (increment 'it' by 1)
            // Go to the second node in the line (increment 'it' by 1)
            it += 2;
        }
    }

    //  ...then the "north" nodes...
    if ( _width > 2 ) {
        Node *it = &_nodes[1];
        for ( int i = 1 ; i != _width - 1 ; ++i ) {
            Node *const neighbors[5] = {
                    node_s(it),
                    node_w(it),
                    node_e(it),
                    node_sw(it),
                    node_se(it)
            };

            for ( int j = 0 ; j != 5 ; ++j )
                it->adj.insert(neighbors[j]);

            ++it;
        }
    }

    //  ...then the "south" nodes...
    if ( _width > 2 && _height > 1 ) {
        Node *it = &((*this)[1][_height - 1]);
        for ( int i = 1 ; i != _width - 1 ; ++i ) {
            Node *const neighbors[5] = {
                    node_n(it),
                    node_w(it),
                    node_e(it),
                    node_nw(it),
                    node_ne(it)
            };

            for ( int j = 0 ; j != 5 ; ++j )
                it->adj.insert(neighbors[j]);

            ++it;
        }
    }

    //  ...then the "west" nodes...
    if ( _height > 2 ) {
        Node *it = &((*this)[0][1]);
        for ( int i = 1 ; i != _height - 1 ; ++i ) {
            Node *const neighbors[5] = {
                    node_n(it),
                    node_s(it),
                    node_e(it),
                    node_ne(it),
                    node_se(it)
            };

            for ( int j = 0 ; j != 5 ; ++j )
                it->adj.insert(neighbors[j]);

            it = node_s(it);
        }
    }

    //  ...then the "east" nodes...
    if ( _height > 2 && _width > 1 ) {
        Node *it = &((*this)[_width - 1][1]);
        for ( int i = 1 ; i != _height - 1 ; ++i ) {
            Node *const neighbors[5] = {
                    node_n(it),
                    node_s(it),
                    node_w(it),
                    node_nw(it),
                    node_sw(it)
            };

            for ( int j = 0 ; j != 5 ; ++j )
                it->adj.insert(neighbors[j]);

            it = node_s(it);
        }
    }

    //  ...and the last 4 (nw, ne, sw, se) nodes
    {
        Node *const nw = &(*this)[0][0];
        nw->adj.insert(node_e(nw));
        nw->adj.insert(node_se(nw));
        nw->adj.insert(node_s(nw));
    }
    if ( _width > 1 ) {
        Node *const ne = &(*this)[_width - 1][0];
        ne->adj.insert(node_w(ne));
        ne->adj.insert(node_sw(ne));
        ne->adj.insert(node_s(ne));
    }
    if ( _height > 1 ) {
        Node *const sw = &(*this)[0][_height - 1];
        sw->adj.insert(node_e(sw));
        sw->adj.insert(node_ne(sw));
        sw->adj.insert(node_n(sw));
    }
    if ( _width > 1 && _height > 1 ) {
        Node *const se = &(*this)[_width - 1][_height - 1];
        se->adj.insert(node_w(se));
        se->adj.insert(node_nw(se));
        se->adj.insert(node_n(se));
    }
}

inline PixelGraph::Node &PixelGraph::ColumnView::operator[](int line)
{
    return _nodes[line * _width + _column];
}

} // namespace Tracer

#endif // LIBDEPIXELIZE_TRACER_PIXELGRAPH_H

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
