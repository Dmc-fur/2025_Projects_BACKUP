/****************************************************************************
** Meta object code from reading C++ file 'alarmmanager.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../data/alarmmanager.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'alarmmanager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_AlarmManager_t {
    QByteArrayData data[8];
    char stringdata0[85];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_AlarmManager_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_AlarmManager_t qt_meta_stringdata_AlarmManager = {
    {
QT_MOC_LITERAL(0, 0, 12), // "AlarmManager"
QT_MOC_LITERAL(1, 13, 11), // "alarmRaised"
QT_MOC_LITERAL(2, 25, 0), // ""
QT_MOC_LITERAL(3, 26, 18), // "QtSQLop::AlarmType"
QT_MOC_LITERAL(4, 45, 4), // "type"
QT_MOC_LITERAL(5, 50, 19), // "QtSQLop::AlarmLevel"
QT_MOC_LITERAL(6, 70, 5), // "level"
QT_MOC_LITERAL(7, 76, 8) // "timeText"

    },
    "AlarmManager\0alarmRaised\0\0QtSQLop::AlarmType\0"
    "type\0QtSQLop::AlarmLevel\0level\0timeText"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_AlarmManager[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       1,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    3,   19,    2, 0x06 /* Public */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3, 0x80000000 | 5, QMetaType::QString,    4,    6,    7,

       0        // eod
};

void AlarmManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        AlarmManager *_t = static_cast<AlarmManager *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->alarmRaised((*reinterpret_cast< QtSQLop::AlarmType(*)>(_a[1])),(*reinterpret_cast< QtSQLop::AlarmLevel(*)>(_a[2])),(*reinterpret_cast< QString(*)>(_a[3]))); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (AlarmManager::*_t)(QtSQLop::AlarmType , QtSQLop::AlarmLevel , QString );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&AlarmManager::alarmRaised)) {
                *result = 0;
                return;
            }
        }
    }
}

const QMetaObject AlarmManager::staticMetaObject = {
    { &QObject::staticMetaObject, qt_meta_stringdata_AlarmManager.data,
      qt_meta_data_AlarmManager,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *AlarmManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *AlarmManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_AlarmManager.stringdata0))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int AlarmManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void AlarmManager::alarmRaised(QtSQLop::AlarmType _t1, QtSQLop::AlarmLevel _t2, QString _t3)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)), const_cast<void*>(reinterpret_cast<const void*>(&_t2)), const_cast<void*>(reinterpret_cast<const void*>(&_t3)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
