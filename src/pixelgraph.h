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

#include <gdkmm/pixbuf.h>
#include <vector>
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
        std::vector<Node*> adj;
    };

    class ColumnView
    {
    public:
        ColumnView(std::vector<Node> &nodes, size_t width, size_t column) :
            _nodes(nodes), _width(width), _column(column)
        {}

        Node &operator[](size_t line);

    private:
        std::vector<Node> &_nodes;
        const size_t _width;
        const size_t _column;
    };

    PixelGraph(Glib::RefPtr<Gdk::Pixbuf> pixbuf);

    ColumnView operator[](size_t column);

    int width() const;
    int height() const;

private:
    PixelGraph(const PixelGraph&);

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
    _nodes(_width * _height)
{
    // Initialize the graph using the pixels' color data
    guint8 *pixels = pixbuf->get_pixels();
    Node *dest = &_nodes[0];
    const int n_channels = pixbuf->get_n_channels();
    const int rowpadding
        = pixbuf->get_rowstride() / pixbuf->get_n_channels() - _width;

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

inline PixelGraph::ColumnView PixelGraph::operator[](size_t column)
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

inline PixelGraph::Node &PixelGraph::ColumnView::operator[](size_t line)
{
    return _nodes[line * _width + _column];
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
