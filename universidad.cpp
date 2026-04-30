#include <iostream>
#include <string>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <libpq-fe.h>   // Cabecera de libpq

using namespace std;

// ========== Variables globales ==========
PGconn *conn = nullptr;          // Objeto de conexión

// ========== Parámetros de conexión ==========
#define CONNINFO "host=localhost dbname=universidad user=postgres password=s/373KwR"

// ========== Prototipos de funciones ==========
void conectar();
void desconectar();
void mostrarMenuPrincipal();
void menuAlumnos();
void menuCursos();
void menuSecciones();
void menuAlumnosCursos();
void menuAlumnosSeccion();

// --- Funciones CRUD para Alumnos ---
void listarAlumnos();
void insertarAlumno();
void modificarAlumno();
void eliminarAlumno();

// --- Funciones CRUD para Cursos ---
void listarCursos();
void insertarCurso();
void modificarCurso();
void eliminarCurso();

// --- Funciones CRUD para Secciones ---
void listarSecciones();
void insertarSeccion();
void modificarSeccion();
void eliminarSeccion();

// --- Funciones para Alumnos - Cursos ---
void listarAsignacionesCursos();
void asignarCursoAlumno();
void eliminarAsignacionCurso();

// --- Funciones para Alumnos - Sección ---
void listarAsignacionesSeccion();
void asignarSeccionAlumno();
void modificarAsignacionSeccion();
void eliminarAsignacionSeccion();

// ---------- Implementaciones ----------

// Conectar a la base de datos PostgreSQL
void conectar() {
    conn = PQconnectdb(CONNINFO);
    if (PQstatus(conn) != CONNECTION_OK) {
        cerr << "Error de conexión: " << PQerrorMessage(conn) << endl;
        PQfinish(conn);
        exit(1);
    }
    cout << "Conectado a la base de datos 'universidad'.\n";
}

// Cerrar la conexión de forma ordenada
void desconectar() {
    if (conn) {
        PQfinish(conn);
        cout << "Conexión cerrada.\n";
    }
}

// Menú principal
void mostrarMenuPrincipal() {
    int opcion;
    do {
        cout << "\n======== SISTEMA UNIVERSIDAD =========\n";
        cout << "1. Alumnos\n";
        cout << "2. Cursos\n";
        cout << "3. Secciones\n";
        cout << "4. Alumnos - Cursos\n";
        cout << "5. Alumnos - Seccion\n";
        cout << "6. Salir\n";
        cout << "Seleccione una opcion: ";
        cin >> opcion;
        cin.ignore();  // limpiar el salto de línea residual

        switch (opcion) {
            case 1: menuAlumnos(); break;
            case 2: menuCursos(); break;
            case 3: menuSecciones(); break;
            case 4: menuAlumnosCursos(); break;
            case 5: menuAlumnosSeccion(); break;
            case 6: cout << "Saliendo del sistema...\n"; break;
            default: cout << "Opcion invalida, intente de nuevo.\n";
        }
    } while (opcion != 6);
}

// ==================== MÓDULO ALUMNOS ====================
void menuAlumnos() {
    int opcion;
    do {
        cout << "\n==== MODULO ALUMNOS ====\n";
        cout << "1. Listar\n";
        cout << "2. Grabar\n";
        cout << "3. Modificar\n";
        cout << "4. Eliminar\n";
        cout << "5. Regresar\n";
        cout << "Seleccione: ";
        cin >> opcion;
        cin.ignore();

        switch (opcion) {
            case 1: listarAlumnos(); break;
            case 2: insertarAlumno(); break;
            case 3: modificarAlumno(); break;
            case 4: eliminarAlumno(); break;
            case 5: break;
            default: cout << "Opcion invalida.\n";
        }
    } while (opcion != 5);
}

// Listar alumnos con sus cursos (agrupados) y sección
void listarAlumnos() {
    // LEFT JOIN y STRING_AGG para mostrar cursos en una sola línea
    const char* query =
        "SELECT a.id, a.nombres, a.apellidos, a.carnet, "
        "       COALESCE(STRING_AGG(c.nombre, ', '), 'Sin cursos') AS cursos, "
        "       COALESCE(s.nombre, 'Sin seccion') AS seccion "
        "FROM alumnos a "
        "LEFT JOIN alumnos_cursos ac ON a.id = ac.alumno_id "
        "LEFT JOIN cursos c ON ac.curso_id = c.id "
        "LEFT JOIN alumnos_seccion ase ON a.id = ase.alumno_id "
        "LEFT JOIN secciones s ON ase.seccion_id = s.id "
        "GROUP BY a.id, a.nombres, a.apellidos, a.carnet, s.nombre "
        "ORDER BY a.id;";

    PGresult *res = PQexec(conn, query);
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Error en listar alumnos: " << PQerrorMessage(conn) << endl;
        PQclear(res);
        return;
    }

    int filas = PQntuples(res);
    cout << "\n--- Lista de Alumnos ---\n";
    for (int i = 0; i < filas; i++) {
        cout << "ID: " << PQgetvalue(res, i, 0)
             << ", Nombre: " << PQgetvalue(res, i, 1) << " " << PQgetvalue(res, i, 2)
             << ", Carnet: " << PQgetvalue(res, i, 3)
             << ", Cursos: " << PQgetvalue(res, i, 4)
             << ", Seccion: " << PQgetvalue(res, i, 5) << endl;
    }
    PQclear(res);
}

// Insertar un nuevo alumno
void insertarAlumno() {
    string nombres, apellidos, carnet;
    cout << "Nombres: "; getline(cin, nombres);
    cout << "Apellidos: "; getline(cin, apellidos);
    cout << "Carnet: "; getline(cin, carnet);

    // Construir sentencia SQL (precaución: mejorar con parámetros en producción)
    stringstream ss;
    ss << "INSERT INTO alumnos (nombres, apellidos, carnet) VALUES ('"
       << nombres << "', '" << apellidos << "', '" << carnet << "');";

    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Error al insertar alumno: " << PQerrorMessage(conn) << endl;
    } else {
        cout << "Alumno grabado exitosamente.\n";
    }
    PQclear(res);
}

// Modificar datos de un alumno existente
void modificarAlumno() {
    int id;
    cout << "ID del alumno a modificar: ";
    cin >> id; cin.ignore();
    string nombres, apellidos, carnet;
    cout << "Nuevos nombres: "; getline(cin, nombres);
    cout << "Nuevos apellidos: "; getline(cin, apellidos);
    cout << "Nuevo carnet: "; getline(cin, carnet);

    stringstream ss;
    ss << "UPDATE alumnos SET nombres='" << nombres
       << "', apellidos='" << apellidos
       << "', carnet='" << carnet
       << "' WHERE id=" << id << ";";

    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Error al modificar alumno: " << PQerrorMessage(conn) << endl;
    } else if (PQntuples(res) == 0 && atoi(PQcmdTuples(res)) == 0) {
        cout << "No se encontró alumno con ID " << id << ".\n";
    } else {
        cout << "Alumno modificado.\n";
    }
    PQclear(res);
}

// Eliminar un alumno (las asignaciones se borran por CASCADE)
void eliminarAlumno() {
    int id;
    cout << "ID del alumno a eliminar: ";
    cin >> id; cin.ignore();

    stringstream ss;
    ss << "DELETE FROM alumnos WHERE id=" << id << ";";

    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Error al eliminar alumno: " << PQerrorMessage(conn) << endl;
    } else {
        cout << "Alumno eliminado (si existía).\n";
    }
    PQclear(res);
}

// ==================== MÓDULO CURSOS ====================
void menuCursos() {
    int opcion;
    do {
        cout << "\n==== MODULO CURSOS ====\n";
        cout << "1. Listar\n2. Grabar\n3. Modificar\n4. Eliminar\n5. Regresar\n";
        cout << "Seleccione: ";
        cin >> opcion; cin.ignore();
        switch (opcion) {
            case 1: listarCursos(); break;
            case 2: insertarCurso(); break;
            case 3: modificarCurso(); break;
            case 4: eliminarCurso(); break;
            case 5: break;
            default: cout << "Opcion invalida.\n";
        }
    } while (opcion != 5);
}

void listarCursos() {
    PGresult *res = PQexec(conn, "SELECT id, nombre, codigo FROM cursos ORDER BY id;");
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Error listar cursos: " << PQerrorMessage(conn) << endl;
        PQclear(res);
        return;
    }
    cout << "\n--- Lista de Cursos ---\n";
    for (int i = 0; i < PQntuples(res); i++) {
        cout << "ID: " << PQgetvalue(res, i, 0)
             << ", Nombre: " << PQgetvalue(res, i, 1)
             << ", Codigo: " << PQgetvalue(res, i, 2) << endl;
    }
    PQclear(res);
}

void insertarCurso() {
    string nombre, codigo;
    cout << "Nombre del curso: "; getline(cin, nombre);
    cout << "Codigo: "; getline(cin, codigo);
    stringstream ss;
    ss << "INSERT INTO cursos (nombre, codigo) VALUES ('" << nombre << "', '" << codigo << "');";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        cerr << "Error al grabar curso: " << PQerrorMessage(conn) << endl;
    else
        cout << "Curso grabado.\n";
    PQclear(res);
}

void modificarCurso() {
    int id;
    cout << "ID del curso a modificar: "; cin >> id; cin.ignore();
    string nombre, codigo;
    cout << "Nuevo nombre: "; getline(cin, nombre);
    cout << "Nuevo codigo: "; getline(cin, codigo);
    stringstream ss;
    ss << "UPDATE cursos SET nombre='" << nombre << "', codigo='" << codigo << "' WHERE id=" << id << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        cerr << "Error modificar curso: " << PQerrorMessage(conn) << endl;
    else
        cout << "Curso modificado.\n";
    PQclear(res);
}

void eliminarCurso() {
    int id;
    cout << "ID del curso a eliminar: "; cin >> id; cin.ignore();
    stringstream ss;
    ss << "DELETE FROM cursos WHERE id=" << id << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        // Restricción de integridad referencial probablemente
        cerr << "No se pudo eliminar el curso. Asegúrese de que no tenga alumnos asignados.\n";
        cerr << PQerrorMessage(conn) << endl;
    } else {
        cout << "Curso eliminado.\n";
    }
    PQclear(res);
}

// ==================== MÓDULO SECCIONES ====================
void menuSecciones() {
    int opcion;
    do {
        cout << "\n==== MODULO SECCIONES ====\n";
        cout << "1. Listar\n2. Grabar\n3. Modificar\n4. Eliminar\n5. Regresar\n";
        cout << "Seleccione: ";
        cin >> opcion; cin.ignore();
        switch (opcion) {
            case 1: listarSecciones(); break;
            case 2: insertarSeccion(); break;
            case 3: modificarSeccion(); break;
            case 4: eliminarSeccion(); break;
            case 5: break;
            default: cout << "Opcion invalida.\n";
        }
    } while (opcion != 5);
}

void listarSecciones() {
    PGresult *res = PQexec(conn, "SELECT id, nombre, jornada FROM secciones ORDER BY id;");
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Error listar secciones: " << PQerrorMessage(conn) << endl;
        PQclear(res);
        return;
    }
    cout << "\n--- Lista de Secciones ---\n";
    for (int i = 0; i < PQntuples(res); i++) {
        cout << "ID: " << PQgetvalue(res, i, 0)
             << ", Nombre: " << PQgetvalue(res, i, 1)
             << ", Jornada: " << PQgetvalue(res, i, 2) << endl;
    }
    PQclear(res);
}

void insertarSeccion() {
    string nombre, jornada;
    cout << "Nombre de la seccion: "; getline(cin, nombre);
    cout << "Jornada (Matutina/Vespertina): "; getline(cin, jornada);
    stringstream ss;
    ss << "INSERT INTO secciones (nombre, jornada) VALUES ('" << nombre << "', '" << jornada << "');";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        cerr << "Error grabar seccion: " << PQerrorMessage(conn) << endl;
    else
        cout << "Seccion grabada.\n";
    PQclear(res);
}

void modificarSeccion() {
    int id;
    cout << "ID de la seccion a modificar: "; cin >> id; cin.ignore();
    string nombre, jornada;
    cout << "Nuevo nombre: "; getline(cin, nombre);
    cout << "Nueva jornada: "; getline(cin, jornada);
    stringstream ss;
    ss << "UPDATE secciones SET nombre='" << nombre << "', jornada='" << jornada << "' WHERE id=" << id << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        cerr << "Error modificar seccion: " << PQerrorMessage(conn) << endl;
    else
        cout << "Seccion modificada.\n";
    PQclear(res);
}

void eliminarSeccion() {
    int id;
    cout << "ID de la seccion a eliminar: "; cin >> id; cin.ignore();
    stringstream ss;
    ss << "DELETE FROM secciones WHERE id=" << id << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "No se pudo eliminar la seccion. Verifique que no tenga alumnos asignados.\n";
        cerr << PQerrorMessage(conn) << endl;
    } else {
        cout << "Seccion eliminada.\n";
    }
    PQclear(res);
}

// ==================== MÓDULO ALUMNOS - CURSOS ====================
void menuAlumnosCursos() {
    int opcion;
    do {
        cout << "\n==== MODULO ALUMNOS - CURSOS ====\n";
        cout << "1. Listar asignaciones\n";
        cout << "2. Asignar curso a alumno\n";
        cout << "3. Eliminar asignacion\n";
        cout << "4. Regresar\n";
        cout << "Seleccione: ";
        cin >> opcion; cin.ignore();
        switch (opcion) {
            case 1: listarAsignacionesCursos(); break;
            case 2: asignarCursoAlumno(); break;
            case 3: eliminarAsignacionCurso(); break;
            case 4: break;
            default: cout << "Opcion invalida.\n";
        }
    } while (opcion != 4);
}

void listarAsignacionesCursos() {
    const char* query =
        "SELECT ac.id, a.nombres, a.apellidos, c.nombre "
        "FROM alumnos_cursos ac "
        "JOIN alumnos a ON ac.alumno_id = a.id "
        "JOIN cursos c ON ac.curso_id = c.id "
        "ORDER BY ac.id;";
    PGresult *res = PQexec(conn, query);
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Error listar: " << PQerrorMessage(conn) << endl;
        PQclear(res);
        return;
    }
    cout << "\n--- Asignaciones Alumno-Curso ---\n";
    for (int i = 0; i < PQntuples(res); i++) {
        cout << "ID Asig: " << PQgetvalue(res, i, 0)
             << ", Alumno: " << PQgetvalue(res, i, 1) << " " << PQgetvalue(res, i, 2)
             << ", Curso: " << PQgetvalue(res, i, 3) << endl;
    }
    PQclear(res);
}

void asignarCursoAlumno() {
    int idAlumno, idCurso;
    cout << "ID del alumno: "; cin >> idAlumno;
    cout << "ID del curso: ";  cin >> idCurso;
    cin.ignore();
    stringstream ss;
    ss << "INSERT INTO alumnos_cursos (alumno_id, curso_id) VALUES (" << idAlumno << ", " << idCurso << ");";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Error al asignar. Puede que ya exista o IDs inválidos.\n";
        cerr << PQerrorMessage(conn) << endl;
    } else {
        cout << "Asignación realizada.\n";
    }
    PQclear(res);
}

void eliminarAsignacionCurso() {
    int idAsig;
    cout << "ID de la asignación a eliminar: "; cin >> idAsig; cin.ignore();
    stringstream ss;
    ss << "DELETE FROM alumnos_cursos WHERE id=" << idAsig << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        cerr << "Error al eliminar: " << PQerrorMessage(conn) << endl;
    else
        cout << "Asignación eliminada.\n";
    PQclear(res);
}

// ==================== MÓDULO ALUMNOS - SECCIÓN ====================
void menuAlumnosSeccion() {
    int opcion;
    do {
        cout << "\n==== MODULO ALUMNOS - SECCIÓN ====\n";
        cout << "1. Listar asignaciones\n";
        cout << "2. Asignar seccion a alumno\n";
        cout << "3. Modificar asignacion\n";
        cout << "4. Eliminar asignacion\n";
        cout << "5. Regresar\n";
        cout << "Seleccione: ";
        cin >> opcion; cin.ignore();
        switch (opcion) {
            case 1: listarAsignacionesSeccion(); break;
            case 2: asignarSeccionAlumno(); break;
            case 3: modificarAsignacionSeccion(); break;
            case 4: eliminarAsignacionSeccion(); break;
            case 5: break;
            default: cout << "Opcion invalida.\n";
        }
    } while (opcion != 5);
}

void listarAsignacionesSeccion() {
    const char* query =
        "SELECT ase.id, a.nombres, a.apellidos, s.nombre, s.jornada "
        "FROM alumnos_seccion ase "
        "JOIN alumnos a ON ase.alumno_id = a.id "
        "JOIN secciones s ON ase.seccion_id = s.id "
        "ORDER BY ase.id;";
    PGresult *res = PQexec(conn, query);
    if (PQresultStatus(res) != PGRES_TUPLES_OK) {
        cerr << "Error listar: " << PQerrorMessage(conn) << endl;
        PQclear(res);
        return;
    }
    cout << "\n--- Asignaciones Alumno-Sección ---\n";
    for (int i = 0; i < PQntuples(res); i++) {
        cout << "ID Asig: " << PQgetvalue(res, i, 0)
             << ", Alumno: " << PQgetvalue(res, i, 1) << " " << PQgetvalue(res, i, 2)
             << ", Seccion: " << PQgetvalue(res, i, 3)
             << " (" << PQgetvalue(res, i, 4) << ")\n";
    }
    PQclear(res);
}

void asignarSeccionAlumno() {
    int idAlumno, idSeccion;
    cout << "ID del alumno: "; cin >> idAlumno;
    cout << "ID de la seccion: "; cin >> idSeccion;
    cin.ignore();
    stringstream ss;
    ss << "INSERT INTO alumnos_seccion (alumno_id, seccion_id) VALUES (" << idAlumno << ", " << idSeccion << ");";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Error al asignar. El alumno quizás ya tiene sección o IDs inválidos.\n";
        cerr << PQerrorMessage(conn) << endl;
    } else {
        cout << "Sección asignada al alumno.\n";
    }
    PQclear(res);
}

void modificarAsignacionSeccion() {
    int idAlumno, idNuevaSeccion;
    cout << "ID del alumno: "; cin >> idAlumno;
    cout << "ID de la nueva seccion: "; cin >> idNuevaSeccion;
    cin.ignore();
    // Para modificar, como hay UNIQUE(alumno_id) podemos hacer UPDATE directamente
    stringstream ss;
    ss << "UPDATE alumnos_seccion SET seccion_id=" << idNuevaSeccion
       << " WHERE alumno_id=" << idAlumno << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK) {
        cerr << "Error al modificar: " << PQerrorMessage(conn) << endl;
    } else if (atoi(PQcmdTuples(res)) == 0) {
        cout << "El alumno no tenía sección asignada. Use la opción 'Asignar'.\n";
    } else {
        cout << "Sección modificada.\n";
    }
    PQclear(res);
}

void eliminarAsignacionSeccion() {
    int idAlumno;
    cout << "ID del alumno: "; cin >> idAlumno; cin.ignore();
    stringstream ss;
    ss << "DELETE FROM alumnos_seccion WHERE alumno_id=" << idAlumno << ";";
    PGresult *res = PQexec(conn, ss.str().c_str());
    if (PQresultStatus(res) != PGRES_COMMAND_OK)
        cerr << "Error al eliminar: " << PQerrorMessage(conn) << endl;
    else
        cout << "Asignación eliminada.\n";
    PQclear(res);
}


// ---------- main ----------
int main() {
    conectar();               // Establecer conexión
    mostrarMenuPrincipal();   // Bucle de menús
    desconectar();            // Cerrar conexión al salir
    return 0;
}