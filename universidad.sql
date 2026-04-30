-- Database: universidad

-- DROP DATABASE IF EXISTS universidad;

CREATE DATABASE universidad
    WITH
    OWNER = postgres
    ENCODING = 'UTF8'
    LC_COLLATE = 'Spanish_Guatemala.1252'
    LC_CTYPE = 'Spanish_Guatemala.1252'
    LOCALE_PROVIDER = 'libc'
    TABLESPACE = pg_default
    CONNECTION LIMIT = -1
    IS_TEMPLATE = False;

-- =============================================
-- Tabla: alumnos
-- =============================================
CREATE TABLE alumnos (
    id SERIAL PRIMARY KEY,
    nombres VARCHAR(100) NOT NULL,
    apellidos VARCHAR(100) NOT NULL,
    carnet VARCHAR(20) UNIQUE NOT NULL
);

-- =============================================
-- Tabla: cursos
-- =============================================
CREATE TABLE cursos (
    id SERIAL PRIMARY KEY,
    nombre VARCHAR(100) NOT NULL,
    codigo VARCHAR(20) UNIQUE NOT NULL
);

-- =============================================
-- Tabla: secciones
-- =============================================
CREATE TABLE secciones (
    id SERIAL PRIMARY KEY,
    nombre VARCHAR(100) NOT NULL,
    jornada VARCHAR(50) NOT NULL
);

-- =============================================
-- Tabla: relaciona alumnos con cursos
-- =============================================
CREATE TABLE alumnos_cursos (
    id SERIAL PRIMARY KEY,
    alumno_id INT NOT NULL REFERENCES alumnos(id) ON DELETE CASCADE,
    curso_id INT NOT NULL REFERENCES cursos(id) ON DELETE RESTRICT,
    UNIQUE(alumno_id, curso_id)
);

-- =============================================
-- Tabla: relaciona alumnos con secciones
-- =============================================
CREATE TABLE alumnos_seccion (
    id SERIAL PRIMARY KEY,
    alumno_id INT NOT NULL REFERENCES alumnos(id) ON DELETE CASCADE,
    seccion_id INT NOT NULL REFERENCES secciones(id) ON DELETE RESTRICT,
    UNIQUE(alumno_id)
);
