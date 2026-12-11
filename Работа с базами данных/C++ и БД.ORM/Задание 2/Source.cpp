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

int main()
{
    try
    {
        std::string ConStr =
            "host=localhost "
            "port=5432 "
            "dbname=BDORM "
            "user=postgres "
            "password=123Qwe$$";

        auto postgres = std::make_unique<Wt::Dbo::backend::Postgres>(ConStr);

        Wt::Dbo::Session session;
        session.setConnection(std::move(postgres));
        session.mapClass<publisher>("publisher");
        session.mapClass<shop>("shop");
        session.mapClass<book>("book");
        session.mapClass<stock>("stock");
        session.mapClass<sale>("sale");
        session.createTables();

        Wt::Dbo::Transaction transaction(session);   

        // --- издательства ---
        auto prosveshenie = session.add(std::make_unique<publisher>());
        prosveshenie.modify()->name = "Просвещение";

        auto excmo = session.add(std::make_unique<publisher>());
        excmo.modify()->name = "Эксмо";

        auto rosman = session.add(std::make_unique<publisher>());
        rosman.modify()->name = "Росмэн";

        // --- магазины ---
        auto shopChitai = session.add(std::make_unique<shop>());
        shopChitai.modify()->name = "Читай-город";

        auto shopBook24 = session.add(std::make_unique<shop>());
        shopBook24.modify()->name = "Book24";

        // --- книги (связь с издательством — просто присваиваем ptr) ---
        auto geometry = session.add(std::make_unique<book>());
        geometry.modify()->title = "Математика. Геометрия. 7-9 классы. Базовый уровень. Учебник";
        geometry.modify()->publisher = prosveshenie;

        auto sila = session.add(std::make_unique<book>());
        sila.modify()->title = "Сила привычки. Почему мы живем и работаем так, а не иначе";
        sila.modify()->publisher = excmo;

        auto malusya = session.add(std::make_unique<book>());
        malusya.modify()->title = "Усачев А. Малуся и Рогопед (с иллюстрациями Е. Антоненкова)";
        malusya.modify()->publisher =rosman;

        // --- склады: какая книга и в каком магазине ---
        auto stock1 = session.add(std::make_unique<stock>());
        stock1.modify()->book = geometry;
        stock1.modify()->shop = shopChitai;
        stock1.modify()->count = 12;

        auto stock2 = session.add(std::make_unique<stock>());
        stock2.modify()->book = sila;
        stock2.modify()->shop = shopBook24;
        stock2.modify()->count = 5;

        auto stock3 = session.add(std::make_unique<stock>());
        stock3.modify()->book = malusya;
        stock3.modify()->shop = shopChitai;
        stock3.modify()->count = 15;

        // --- продажи ---
        auto sale1 = session.add(std::make_unique<sale>());
        sale1.modify()->price = 850;
        sale1.modify()->date_sale = "2026-12-05";
        sale1.modify()->stock = stock1;
        sale1.modify()->count = 3;

        auto sale2 = session.add(std::make_unique<sale>());
        sale2.modify()->price = 620;
        sale2.modify()->date_sale = "2026-12-09";
        sale2.modify()->stock = stock2;
        sale2.modify()->count = 1;

        std::cout << "Введите имя или идентификатор издателя: ";
        std::string input;
        std::getline(std::cin, input);

        //Wt::Dbo::Transaction transaction{ session };

        // определяем id издателя: по числу — прямой поиск, по имени — по названию
        int publId = -1;
        bool isNumber = !input.empty() &&
            std::all_of(input.begin(), input.end(), [](unsigned char c) { return std::isdigit(c); });

        if (isNumber)
        {
            publId = std::stoi(input);
        }
        else
        {
            auto found = session.query<int>(
                "select id from publisher where name = ?")
                .bind(input)
                .resultList();

            for (int id : found)   // берём первое совпадение, если их несколько
            {
                publId = id;
                break;
            }
        }

        if (publId < 0)
        {
            std::cout << "Издатель не найден" << std::endl;
            return 1;
        }

        // один запрос: все магазины, где есть на складе книги этого издателя
        auto shops = session.query<std::string>(
            "select distinct s.name from stock st "
            "join shop s on st.shop_id = s.id "
            "join book b on st.book_id = b.id "
            "where b.publisher_id = ?")
            .bind(publId)
            .resultList();

        std::cout << "Книги этого издателя продаются в магазинах:" << std::endl;

        bool any = false;
        for (const auto& shopName : shops)
        {
            std::cout << shopName << std::endl;
            any = true;
        }

        if (!any)
            std::cout << "Книг этого издателя в магазинах нет" << std::endl;
    }

    catch (const Wt::Dbo::Exception& e)
    {
        std::cout << e.what() << std::endl;
        return 1;
    }

    return 0;
}