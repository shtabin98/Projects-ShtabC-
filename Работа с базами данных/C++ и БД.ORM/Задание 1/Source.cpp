#include <Wt/Dbo/Dbo.h>
#include <Wt/Dbo/backend/Postgres.h>
#include <iostream>

class book;

class publisher
{
public:
    std::string name = "";
    Wt::Dbo::collection<Wt::Dbo::ptr<book>> books;

    template<class Action>
    void persist(Action& a)
    {
        Wt::Dbo::field(a, name, "name");
        Wt::Dbo::hasMany(a, books, Wt::Dbo::ManyToOne, "publisher");
    }
};

class shop
{
public:
    std::string name = "";

    template<class Action>
    void persist(Action& a)
    {
        Wt::Dbo::field(a, name, "name");
    }
};

class book
{
public:
    std::string title = "";
    Wt::Dbo::ptr<publisher> publisher;

    template<class Action>
    void persist(Action& a)
    {
        Wt::Dbo::field(a, title, "title");
        Wt::Dbo::belongsTo(a, publisher, "publisher");
    }
};

class stock
{
public:
    Wt::Dbo::ptr<book> book;
    Wt::Dbo::ptr<shop> shop;
    int count{};

    template<class Action>
    void persist(Action& a)
    {
        Wt::Dbo::belongsTo(a, book, "book");
        Wt::Dbo::belongsTo(a, shop, "shop");
        Wt::Dbo::field(a, count, "count");
    }
};

class sale
{
public:
    int price{};
    std::string date_sale{};
    Wt::Dbo::ptr<stock> stock;
    int count{};

    template<class Action>
    void persist(Action& a)
    {
        Wt::Dbo::field(a, price, "price");
        Wt::Dbo::field(a, date_sale, "date_sale");
        Wt::Dbo::belongsTo(a, stock, "stock");
        Wt::Dbo::field(a, count, "count");
    }
};
