--Таблица с музыкальными жанрами
create table if not exists music_genre(
	id serial primary key,
	genre varchar(60) not null
);

--Таблица с исполнителями
create table if not exists musician(
	id serial primary key,
	musician_name varchar(60) not null
);

--Таблица с альбомами
create table if not exists album( 
	id serial primary key,
	year integer,
	album_name varchar(60) not null
);

--Таблица с треками
create table if not exists track( 
	id serial primary key,
	duration integer,
	track_name varchar(60) not null
);

--Таблица со сборниками
create table if not exists collection( 
	id serial primary key,
 	year integer,
	collection_name varchar(60) not null
);
--Объединющая таблица жанр-исполнитель
CREATE TABLE IF NOT EXISTS GenreMusician(
	music_genre_id INTEGER REFERENCES music_genre(id),
	musician_id INTEGER REFERENCES musician (id),
	CONSTRAINT pk1 PRIMARY KEY (music_genre_id, musician_id)
);

--Объединющая таблица исполнитель-альбом
CREATE TABLE IF NOT EXISTS MusicianAlbum(
	musician_id INTEGER REFERENCES musician(id),
	album_id INTEGER REFERENCES album(id),
	CONSTRAINT pk2 PRIMARY KEY (musician_id, album_id)
);

--Объединющая таблица трек-сборник
CREATE TABLE IF NOT EXISTS TrackCollection(
	track_id INTEGER REFERENCES track(id),
	collection_id INTEGER REFERENCES collection(id),
	CONSTRAINT pk3 PRIMARY KEY (track_id, collection_id)
);

--Объединющая таблица трек-альбом (для следующих заданий)
CREATE TABLE IF NOT EXISTS TrackAlbum(
    track_id INTEGER REFERENCES track(id),
    album_id INTEGER REFERENCES album(id),
    CONSTRAINT pk4 PRIMARY KEY (track_id, album_id)
);