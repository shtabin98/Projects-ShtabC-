#include <pqxx/pqxx>
#include <iostream>
#include <string>
#include <vector>
#include <optional>

struct Client {
    int id = 0;
    std::string firstname;
    std::string lastname;
    std::string email;
    std::vector<std::string> phones;
};

struct ClientFilter {
    std::optional<std::string> firstname;
    std::optional<std::string> lastname;
    std::optional<std::string> email;
    std::optional<std::string> phone;
};

class ClientDB {
public:
    explicit ClientDB(const std::string& conn_info) : conn_(conn_info) {
        createSchema();
    }

    void createSchema() {
        pqxx::work txn(conn_);

        //Для проведения тестов, полностью очитска данных
        txn.exec("TRUNCATE TABLE phone, client RESTART IDENTITY CASCADE;");

        txn.exec(
            "CREATE TABLE IF NOT EXISTS client ("
            " id SERIAL PRIMARY KEY,"
            " firstname TEXT NOT NULL,"
            " lastname TEXT NOT NULL,"
            " email TEXT NOT NULL UNIQUE);"
        );
        txn.exec(
            "CREATE TABLE IF NOT EXISTS phone ("
            " id SERIAL PRIMARY KEY,"
            " client_id INTEGER NOT NULL REFERENCES client(id) ON DELETE CASCADE,"
            " number TEXT NOT NULL UNIQUE);"
        );
        txn.commit();
    }

    int addClient(const std::string& firstname,
        const std::string& lastname,
        const std::string& email) {
        if (firstname.empty() || lastname.empty() || email.empty())
            throw std::invalid_argument("Имя, фамилия и email не должны быть пустыми");

        pqxx::params args;
        args.append(firstname);
        args.append(lastname);
        args.append(email);

        pqxx::work txn(conn_);
        auto r = txn.exec(
            "INSERT INTO client(firstname, lastname, email) VALUES($1, $2, $3) RETURNING id;",
            args
        );
        txn.commit();
        return r[0][0].as<int>();
    }

    void addPhone(int client_id, const std::string& number) {
        if (number.empty())
            throw std::invalid_argument("Номер телефона пуст");
        if (!clientExists(client_id))
            throw std::invalid_argument("Клиент с id=" + std::to_string(client_id) + " не найден");

        pqxx::params args;
        args.append(client_id);
        args.append(number);

        pqxx::work txn(conn_);
        txn.exec("INSERT INTO phone(client_id, number) VALUES($1, $2);", args);
        txn.commit();
    }

    void updateClient(const Client& c) {
        if (!clientExists(c.id))
            throw std::invalid_argument("Клиент с id=" + std::to_string(c.id) + " не найден");

        pqxx::params args;
        args.append(c.firstname);
        args.append(c.lastname);
        args.append(c.email);
        args.append(c.id);

        pqxx::work txn(conn_);
        txn.exec(
            "UPDATE client SET firstname = $1, lastname = $2, email = $3 WHERE id = $4;",
            args
        );
        txn.commit();
    }

    void removePhone(int client_id, const std::string& number) {
        pqxx::params args;
        args.append(client_id);
        args.append(number);

        pqxx::work txn(conn_);
        auto r = txn.exec(
            "DELETE FROM phone WHERE client_id = $1 AND number = $2;",
            args
        );
        txn.commit();

        if (r.affected_rows() == 0)
            throw std::invalid_argument("У клиента нет такого телефона: " + number);
    }

    void removeClient(int client_id) {
        pqxx::params args;
        args.append(client_id);

        pqxx::work txn(conn_);
        auto r = txn.exec("DELETE FROM client WHERE id = $1;", args);
        txn.commit();

        if (r.affected_rows() == 0)
            throw std::invalid_argument("Клиент с id=" + std::to_string(client_id) + " не найден");
    }

    std::vector<Client> find(const ClientFilter& f) const {
        std::string sql =
            "SELECT DISTINCT c.id, c.firstname, c.lastname, c.email "
            "FROM client c LEFT JOIN phone p ON p.client_id = c.id WHERE TRUE";

        pqxx::params args;
        int n = 0;
        auto like = [](const std::string& v) { return "%" + v + "%"; };

        if (f.firstname) {
            ++n;
            sql += " AND c.firstname ILIKE $" + std::to_string(n);
            args.append(like(*f.firstname));
        }
        if (f.lastname) {
            ++n;
            sql += " AND c.lastname ILIKE $" + std::to_string(n);
            args.append(like(*f.lastname));
        }
        if (f.email) {
            ++n;
            sql += " AND c.email ILIKE $" + std::to_string(n);
            args.append(like(*f.email));
        }
        if (f.phone) {
            ++n;
            sql += " AND p.number ILIKE $" + std::to_string(n);
            args.append(like(*f.phone));
        }

        std::vector<Client> result;
        pqxx::work txn(conn_);
        auto rows = txn.exec(sql, args);

        for (const auto& row : rows) {
            Client c;
            c.id = row["id"].as<int>();
            c.firstname = row["firstname"].as<std::string>();
            c.lastname = row["lastname"].as<std::string>();
            c.email = row["email"].as<std::string>();
            result.push_back(std::move(c));
        }

        for (auto& c : result) {
            c.phones = loadPhones(c.id);
        }
        return result;
    }

private:
    mutable pqxx::connection conn_;

    bool clientExists(int id) const {
        pqxx::params args;
        args.append(id);

        pqxx::work txn(conn_);
        auto r = txn.exec("SELECT 1 FROM client WHERE id = $1;", args);
        return !r.empty();
    }

    std::vector<std::string> loadPhones(int client_id) const {
        pqxx::params args;
        args.append(client_id);

        pqxx::work txn(conn_);
        auto r = txn.exec(
            "SELECT number FROM phone WHERE client_id = $1 ORDER BY id;",
            args
        );

        std::vector<std::string> phones;
        for (const auto& row : r) {
            phones.push_back(row[0].as<std::string>());
        }
        return phones;
    }
};

static void printClient(const Client& c) {
    std::cout << "id=" << c.id << ", " << c.firstname << " " << c.lastname
        << ", email: " << c.email << ", телефоны: ";
    if (c.phones.empty()) {
        std::cout << "нет";
    }
    else {
        for (size_t i = 0; i < c.phones.size(); ++i) {
            if (i) std::cout << ", ";
            std::cout << c.phones[i];
        }
    }
    std::cout << "\n";
}

int main() {
    try {
        // Замените строку подключения на свою, если нужно
        ClientDB db("host=localhost port=5432 dbname=postgres user=postgres password=123Qwe$$");

        int ivan_id = db.addClient("Иван", "Петров", "ivan@example.com");
        db.addClient("Анна", "Сидорова", "anna@example.com");
        db.addClient("Пётр", "Иванов", "petr@example.com");

        db.addPhone(ivan_id, "+7-900-111-22-33");
        db.addPhone(ivan_id, "+7-900-444-55-66");

        std::cout << "Все клиенты:\n";
        for (const auto& c : db.find(ClientFilter{})) {
            printClient(c);
        }

        Client ivan;
        ivan.id = ivan_id;
        ivan.firstname = "Иван";
        ivan.lastname = "Петров-Смирнов";
        ivan.email = "ivan.petrov@example.com";
        db.updateClient(ivan);

        ClientFilter byName;
        byName.lastname = "Сидорова";
        std::cout << "\nПоиск по фамилии 'Сидорова':\n";
        for (const auto& c : db.find(byName)) {
            printClient(c);
        }

        ClientFilter byPhone;
        byPhone.phone = "444-55-66";
        std::cout << "\nПоиск по телефону '444-55-66':\n";
        for (const auto& c : db.find(byPhone)) {
            printClient(c);
        }

        db.removePhone(ivan_id, "+7-900-111-22-33");
        std::cout << "\nПосле удаления телефона у Ивана:\n";
        for (const auto& c : db.find(ClientFilter{})) {
            printClient(c);
        }

        db.removeClient(ivan_id);
        std::cout << "\nПосле удаления Ивана:\n";
        for (const auto& c : db.find(ClientFilter{})) {
            printClient(c);
        }

    }
    catch (const pqxx::sql_error& e) {
        std::cerr << "Ошибка SQL: " << e.what() << "\nЗапрос: " << e.query() << "\n";
        return 1;
    }
    catch (const pqxx::broken_connection& e) {
        std::cerr << "Не удалось подключиться к БД: " << e.what() << "\n";
        return 1;
    }
    catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}