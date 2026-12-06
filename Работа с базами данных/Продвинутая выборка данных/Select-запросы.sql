--Название и продолжительность самого длительного трека.
SELECT track_name, duration
FROM track
ORDER BY duration DESC
LIMIT 1;

--Название треков, продолжительность которых не менее 3,5 минут.
SELECT track_name, duration
FROM track
WHERE duration >= 210;

--Названия сборников, вышедших в период с 2018 по 2020 годы включительно.
SELECT collection_name, year
FROM collection
WHERE year BETWEEN 2018 AND 2020;

--Исполнители, чьё имя состоит из одного слова.
SELECT musician_name
FROM musician
WHERE musician_name NOT LIKE '% %';

--Название треков, которые содержат слова «мой» или «my».
SELECT track_name
FROM track
WHERE lower(track_name) LIKE '%мой%'
   OR lower(track_name) LIKE '%my%';
   
   --Количество исполнителей в каждом жанре.
SELECT g.genre, COUNT(gm.musician_id) AS musicians_count
FROM music_genre g
LEFT JOIN GenreMusician gm ON gm.music_genre_id = g.id
GROUP BY g.genre
ORDER BY musicians_count DESC;

--Количество треков, вошедших в альбомы 2019–2020 годов.
SELECT COUNT(t.id) AS tracks_count
FROM track t
JOIN TrackAlbum ta ON ta.track_id = t.id
JOIN album a ON a.id = ta.album_id
WHERE a.year BETWEEN 2019 AND 2020;

--Средняя продолжительность треков по каждому альбому.
SELECT a.album_name, ROUND(AVG(t.duration), 2) AS avg_sec
FROM album a
JOIN TrackAlbum ta ON ta.album_id = a.id
JOIN track t ON t.id = ta.track_id
GROUP BY a.id, a.album_name
ORDER BY a.album_name;

--Все исполнители, которые не выпустили альбомы в 2020 году.
SELECT m.musician_name
FROM musician m
WHERE NOT EXISTS (
    SELECT 1
    FROM MusicianAlbum ma
    JOIN album a ON a.id = ma.album_id
    WHERE ma.musician_id = m.id AND a.year = 2020
);

--Названия сборников, в которых присутствует Михаил Круг.
SELECT DISTINCT c.collection_name, c.year
FROM collection c
JOIN TrackCollection tc ON tc.collection_id = c.id
JOIN TrackAlbum ta ON ta.track_id = tc.track_id
JOIN MusicianAlbum ma ON ma.album_id = ta.album_id
JOIN musician m ON m.id = ma.musician_id
WHERE m.musician_name = 'Михаил Круг';