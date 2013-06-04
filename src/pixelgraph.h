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

namespace Tracer {

class PixelGraph
{
public:
    class Vertex
    {
    public:
        guint8 rgba[4];
        // Vertices pointing from this
        std::vector<Vertex*> adj;
    };

    class ColumnView
    {
    public:
        ColumnView(std::vector<Vertex> &vertices, size_t width, size_t column) :
            _vertices(vertices), _width(width), _column(column)
        {}

        Vertex &operator[](size_t line);

    private:
        std::vector<Vertex> &_vertices;
        const size_t _width;
        const size_t _column;
    };

    PixelGraph(Glib::RefPtr<Gdk::Pixbuf> pixbuf);

    ColumnView operator[](size_t column);

    int width() const;
    int height() const;

private:
    PixelGraph(const PixelGraph&);

    std::vector<Vertex> _vertices;
    int _width;
    int _height;
};

inline PixelGraph::PixelGraph(Glib::RefPtr<Gdk::Pixbuf> pixbuf) :
    _vertices(pixbuf->get_width() * pixbuf->get_height()),
    _width(pixbuf->get_rowstride() / pixbuf->get_n_channels()),
    _height(pixbuf->get_height())
{
    guint8 *pixels = pixbuf->get_pixels();
    const int n_channels = pixbuf->get_n_channels();
    if (n_channels == 4) {
        for (size_t i = 0;i != pixbuf->get_width() * pixbuf->get_height();++i) {
            for (int j = 0;j != 4;++j)
                _vertices[i].rgba[j] = pixels[j];
            pixels += n_channels;
        }
    } else {
        for (size_t i = 0;i != pixbuf->get_width() * pixbuf->get_height();++i) {
            for (int j = 0;j != 3;++j)
                _vertices[i].rgba[j] = pixels[j];
            _vertices[i].rgba[3] = 0xFF;
            pixels += n_channels;
        }
    }
}

inline PixelGraph::ColumnView PixelGraph::operator[](size_t column)
{
    return ColumnView(_vertices, _width, column);
}

inline int PixelGraph::width() const
{
    return _width;
}

inline int PixelGraph::height() const
{
    return _height;
}

inline PixelGraph::Vertex &PixelGraph::ColumnView::operator[](size_t line)
{
    return _vertices[line * _width + _column];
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
