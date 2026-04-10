#pragma once

#define _USE_MATH_DEFINES 
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#include <cstdint>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <string_view>
#include <optional>

using namespace std::literals;

namespace svg {

    using Color = std::string;

    // Объявив в заголовочном файле константу со спецификатором inline,
    // мы сделаем так, что она будет одной на все единицы трансляции,
    // которые подключают этот заголовок.
    // В противном случае каждая единица трансляции будет использовать свою копию этой константы
    inline const Color NoneColor{ "none" };

    enum class StrokeLineCap {
        BUTT,
        ROUND,
        SQUARE,
    };

    enum class StrokeLineJoin {
        ARCS,
        BEVEL,
        MITER,
        MITER_CLIP,
        ROUND,
    };

    inline std::ostream& operator<<(std::ostream& out, StrokeLineCap line_cap) {
        switch (line_cap) {
        case StrokeLineCap::BUTT: out << "butt"; break;
        case StrokeLineCap::ROUND: out << "round"; break;
        case StrokeLineCap::SQUARE: out << "square"; break;
        }
        return out;
    }

    inline std::ostream& operator<<(std::ostream& out, StrokeLineJoin line_join) {
        switch (line_join) {
        case StrokeLineJoin::ARCS: out << "arcs"; break;
        case StrokeLineJoin::BEVEL: out << "bevel"; break;
        case StrokeLineJoin::MITER: out << "miter"; break;
        case StrokeLineJoin::MITER_CLIP: out << "miter-clip"; break;
        case StrokeLineJoin::ROUND: out << "round"; break;
        }
        return out;
    }

    struct Point {
        Point() = default;
        Point(double x, double y)
            : x(x)
            , y(y) {
        }
        double x = 0;
        double y = 0;
    };

    /*
     * Вспомогательная структура, хранящая контекст для вывода SVG-документа с отступами.
     * Хранит ссылку на поток вывода, текущее значение и шаг отступа при выводе элемента
     */
    struct RenderContext {
        RenderContext(std::ostream& out)
            : out(out) {
        }

        RenderContext(std::ostream& out, int indent_step, int indent = 0)
            : out(out)
            , indent_step(indent_step)
            , indent(indent) {
        }

        RenderContext Indented() const {
            return { out, indent_step, indent + indent_step };
        }

        void RenderIndent() const {
            for (int i = 0; i < indent; ++i) {
                out.put(' ');
            }
        }

        std::ostream& out;
        int indent_step = 0;
        int indent = 0;
    };

    template <typename Owner>
    class PathProps {
    public:
        Owner& SetFillColor(Color color) {
            fill_color_ = std::move(color);
            return AsOwner();
        }
        Owner& SetStrokeColor(Color color) {
            stroke_color_ = std::move(color);
            return AsOwner();
        }

        Owner& SetStrokeWidth(double width) {
            width_ = width;
            return AsOwner();
        }

        Owner& SetStrokeLineCap(StrokeLineCap line_cap) {
            line_cap_ = line_cap;
            return AsOwner();
        }

        Owner& SetStrokeLineJoin(StrokeLineJoin line_join) {
            line_join_ = line_join;
            return AsOwner();
        }

    protected:
        ~PathProps() = default;

        // Метод RenderAttrs выводит в поток общие для всех путей атрибуты
        void RenderAttrs(std::ostream& out) const {
            using namespace std::literals;

            if (fill_color_) {
                out << " fill=\""sv << *fill_color_ << "\""sv;
            }
            if (stroke_color_) {
                out << " stroke=\""sv << *stroke_color_ << "\""sv;
            }
            if (width_) {
                out << " stroke-width=\""sv << *width_ << "\""sv;
            }
            if (line_cap_) {
                out << " stroke-linecap=\""sv << *line_cap_ << "\""sv;
            }
            if (line_join_) {
                out << " stroke-linejoin=\""sv << *line_join_ << "\""sv;
            }
        }

    private:
        Owner& AsOwner() {
            // static_cast безопасно преобразует *this к Owner&,
            // если класс Owner — наследник PathProps
            return static_cast<Owner&>(*this);
        }

        std::optional<Color> fill_color_;
        std::optional<Color> stroke_color_;
        std::optional<double> width_;
        std::optional<StrokeLineCap> line_cap_;
        std::optional<StrokeLineJoin> line_join_;
    };

    /*
     * Абстрактный базовый класс Object служит для унифицированного хранения
     * конкретных тегов SVG-документа
     * Реализует паттерн "Шаблонный метод" для вывода содержимого тега
     */
    class Object {
    public:
        void Render(const RenderContext& context) const;

        virtual ~Object() = default;

    protected:
        virtual void RenderObject(const RenderContext& context) const = 0;
    };


    class ObjectContainer {
    public:
        /*
         Метод Add добавляет в svg-документ любой объект-наследник svg::Object.
         Пример использования:
         Document doc;
         doc.Add(Circle().SetCenter({20, 30}).SetRadius(15));
        */

        virtual ~ObjectContainer() = default;

        template <typename Obj>
        void Add(Obj obj) {
            AddPtr(std::make_unique<Obj>(std::move(obj)));
        }

        virtual void AddPtr(std::unique_ptr<Object>&& obj) = 0;
    };


    // Интерфейс Drawable задаёт объекты, которые можно нарисовать с помощью ObjectContainer
    class Drawable {
    public:
        virtual void Draw(ObjectContainer& container) const = 0;

        virtual ~Drawable() = default;
    };

    /*
     * Класс Circle моделирует элемент <circle> для отображения круга
     * https://developer.mozilla.org/en-US/docs/Web/SVG/Element/circle
     */
    class Circle final : public Object, public PathProps<Circle> {
    public:
        Circle& SetCenter(Point center);
        Circle& SetRadius(double radius);

    private:
        void RenderObject(const RenderContext& context) const override;

        Point center_;
        double radius_ = 1.0;
    };

    /*
     * Класс Polyline моделирует элемент <polyline> для отображения ломаных линий
     * https://developer.mozilla.org/en-US/docs/Web/SVG/Element/polyline
     */
    class Polyline : public Object, public PathProps<Polyline> {
    public:
        // Добавляет очередную вершину к ломаной линии
        Polyline& AddPoint(Point point) {
            points_.push_back(point);
            return *this;
        }

    private:
        void RenderObject(const RenderContext& context) const override {
            auto& out = context.out;
            out << "<polyline points=\"";
            bool is_first = true;
            for (const auto& point : points_) {
                if (!is_first) {
                    out << " "sv;
                }
                out << point.x << ","sv << point.y;
                is_first = false;
            }
            out << "\"";

            // Выводим атрибуты, унаследованные от PathProps
            RenderAttrs(context.out);

            out << "/>";
        };

        std::vector<Point> points_;
    };

    /*
     * Класс Text моделирует элемент <text> для отображения текста
     * https://developer.mozilla.org/en-US/docs/Web/SVG/Element/text
     */
    class Text : public Object, public PathProps<Text> {
    public:
        // Задаёт координаты опорной точки (атрибуты x и y)
        Text& SetPosition(Point pos) {
            pos_ = std::move(pos);
            return *this;
        }

        // Задаёт смещение относительно опорной точки (атрибуты dx, dy)
        Text& SetOffset(Point offset) {
            offset_ = offset;
            return *this;
        }

        // Задаёт размеры шрифта (атрибут font-size)
        Text& SetFontSize(uint32_t size) {
            size_ = size;
            return *this;
        }

        // Задаёт название шрифта (атрибут font-family)
        Text& SetFontFamily(std::string font_family) {
            font_family_ = std::move(font_family);
            return *this;
        }

        // Задаёт толщину шрифта (атрибут font-weight)
        Text& SetFontWeight(std::string font_weight) {
            font_weight_ = std::move(font_weight);
            return *this;
        }

        // Задаёт текстовое содержимое объекта (отображается внутри тега text)
        Text& SetData(std::string data) {
            data_ = data;
            return *this;
        }

        std::string EscapeText(const std::string& text) const {
            std::string result;
            for (char c : text) {
                switch (c) {
                case '\"': result += "&quot;"s; break;
                case '\'': result += "&apos;"s; break;
                case '<': result += "&lt;"s; break;
                case '>': result += "&gt;"s; break;
                case '&': result += "&amp;"s; break;
                default: result += c; break;
                }
            }
            return result;
        }

        // Прочие данные и методы, необходимые для реализации элемента <text>
    private:
        void RenderObject(const RenderContext& context) const override {
            auto& out = context.out;
            out << "<text";

            // Выводим атрибуты, унаследованные от PathProps
            RenderAttrs(context.out);

            out << " x=\"" << pos_.x << "\" y=\"" << pos_.y << "\"";

            out << " dx=\"" << offset_.x << "\" dy=\"" << offset_.y << "\"";

            out << " font-size=\"" << size_ << "\"";

            if (!font_family_.empty()) {
                out << " font-family=\"" << font_family_ << "\"";
            }

            if (!font_weight_.empty()) {
                out << " font-weight=\"" << font_weight_ << "\"";
            }

            out << ">" << EscapeText(data_) << "</text>";
        }

        Point pos_{ 0, 0 };
        Point offset_{ 0, 0 };
        uint32_t size_ = 1;
        std::string font_family_;
        std::string font_weight_;
        std::string data_ = "";
    };

    class Document : public ObjectContainer {
    public:
        Document() = default;

        // Добавляет в svg-документ объект-наследник svg::Object
        void AddPtr(std::unique_ptr<Object>&& obj) override {
            objects_.push_back(std::move(obj));
        }

        // Выводит в ostream svg-представление документа
        void Render(std::ostream& out) const {
            RenderContext ctx(out, 2, 2);
            out << "<?xml version=\"1.0\" encoding=\"UTF-8\" ?>" << std::endl;
            out << "<svg xmlns=\"http://www.w3.org/2000/svg\" version=\"1.1\">" << std::endl;
            for (const auto& obj : objects_) {
                obj->Render(ctx);
            }
            out << "</svg>" << std::endl;
        }

        // Прочие методы и данные, необходимые для реализации класса Document
    private:
        std::vector<std::unique_ptr<Object>> objects_;
    };

}  // namespace svg

namespace shapes {

    class Triangle : public svg::Drawable {
    public:
        Triangle(svg::Point p1, svg::Point p2, svg::Point p3)
            : p1_(p1)
            , p2_(p2)
            , p3_(p3) {
        }

        // Реализует метод Draw интерфейса svg::Drawable
        void Draw(svg::ObjectContainer& container) const override {
            container.Add(svg::Polyline().AddPoint(p1_).AddPoint(p2_).AddPoint(p3_).AddPoint(p1_));
        }

    private:
        svg::Point p1_, p2_, p3_;
    };

    class Star : public svg::Drawable {
    public:
        Star(svg::Point center, double outer_radius, double inner_radius, int num_rays) : center_(center), outer_radius_(outer_radius), inner_radius_(inner_radius), num_rays_(num_rays) {}

        void Draw(svg::ObjectContainer& container) const override {
            using namespace svg;
            Polyline polyline;
            for (int i = 0; i <= num_rays_; ++i) {
                double angle = 2 * M_PI * (i % num_rays_) / num_rays_;
                polyline.AddPoint({ center_.x + outer_radius_ * std::sin(angle), center_.y - outer_radius_ * std::cos(angle) });
                if (i == num_rays_) {
                    break;
                }
                angle += M_PI / num_rays_;
                polyline.AddPoint({ center_.x + inner_radius_ * std::sin(angle), center_.y - inner_radius_ * std::cos(angle) });
            }

            polyline.SetFillColor("red");
            polyline.SetStrokeColor("black");

            container.Add(polyline);
        }

    private:
        svg::Point center_;
        double outer_radius_;
        double inner_radius_;
        int num_rays_;
    };
    class Snowman : public svg::Drawable {
    public:
        Snowman(svg::Point head_center, double head_radius) : head_center_(head_center), head_radius_(head_radius) {}

        void Draw(svg::ObjectContainer& container) const override {
            using namespace svg;
            Circle circle1, circle2, circle3;

            circle1.SetCenter(head_center_);
            circle1.SetRadius(head_radius_);

            auto circle2_center = Point(head_center_.x, head_center_.y + 2 * head_radius_);
            auto  circle2_rad = 1.5 * head_radius_;
            circle2.SetCenter(circle2_center);
            circle2.SetRadius(circle2_rad);

            auto  circle3_center = Point(circle2_center.x, circle2_center.y + 3 * head_radius_);
            auto circle3_rad = 2 * head_radius_;
            circle3.SetCenter(circle3_center);
            circle3.SetRadius(circle3_rad);

            circle3.SetFillColor("rgb(240,240,240)");
            circle3.SetStrokeColor("black");
            circle2.SetFillColor("rgb(240,240,240)");
            circle2.SetStrokeColor("black");
            circle1.SetFillColor("rgb(240,240,240)");
            circle1.SetStrokeColor("black");

            container.Add(circle3);
            container.Add(circle2);
            container.Add(circle1);
        }

    private:
        svg::Point head_center_;
        double head_radius_;
    };

} // namespace shapes

template <typename DrawableIterator>
void DrawPicture(DrawableIterator begin, DrawableIterator end, svg::ObjectContainer& target) {
    for (auto it = begin; it != end; ++it) {
        (*it)->Draw(target);
    }
}

template <typename Container>
void DrawPicture(const Container& container, svg::ObjectContainer& target) {
    using namespace std;
    DrawPicture(begin(container), end(container), target);
}