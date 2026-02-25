/****************************************************************************
** Meta object code from reading C++ file 'setupwidget.h'
**
** Created by: The Qt Meta Object Compiler version 67 (Qt 5.9.8)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../view/setupwidget.h"
#include <QtCore/qbytearray.h>
#include <QtCore/qmetatype.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'setupwidget.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 67
#error "This file was generated using the moc from 5.9.8. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

QT_BEGIN_MOC_NAMESPACE
QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
struct qt_meta_stringdata_SetUpWidget_t {
    QByteArrayData data[11];
    char stringdata0[145];
};
#define QT_MOC_LITERAL(idx, ofs, len) \
    Q_STATIC_BYTE_ARRAY_DATA_HEADER_INITIALIZER_WITH_OFFSET(len, \
    qptrdiff(offsetof(qt_meta_stringdata_SetUpWidget_t, stringdata0) + ofs \
        - idx * sizeof(QByteArrayData)) \
    )
static const qt_meta_stringdata_SetUpWidget_t qt_meta_stringdata_SetUpWidget = {
    {
QT_MOC_LITERAL(0, 0, 11), // "SetUpWidget"
QT_MOC_LITERAL(1, 12, 16), // "settingsAccepted"
QT_MOC_LITERAL(2, 29, 0), // ""
QT_MOC_LITERAL(3, 30, 17), // "RecordingSettings"
QT_MOC_LITERAL(4, 48, 1), // "s"
QT_MOC_LITERAL(5, 50, 14), // "loadFromConfig"
QT_MOC_LITERAL(6, 65, 12), // "loadDefaults"
QT_MOC_LITERAL(7, 78, 16), // "onBrowseVideoDir"
QT_MOC_LITERAL(8, 95, 16), // "onRefreshCameras"
QT_MOC_LITERAL(9, 112, 16), // "onConfirmClicked"
QT_MOC_LITERAL(10, 129, 15) // "onCancelClicked"

    },
    "SetUpWidget\0settingsAccepted\0\0"
    "RecordingSettings\0s\0loadFromConfig\0"
    "loadDefaults\0onBrowseVideoDir\0"
    "onRefreshCameras\0onConfirmClicked\0"
    "onCancelClicked"
};
#undef QT_MOC_LITERAL

static const uint qt_meta_data_SetUpWidget[] = {

 // content:
       7,       // revision
       0,       // classname
       0,    0, // classinfo
       7,   14, // methods
       0,    0, // properties
       0,    0, // enums/sets
       0,    0, // constructors
       0,       // flags
       1,       // signalCount

 // signals: name, argc, parameters, tag, flags
       1,    1,   49,    2, 0x06 /* Public */,

 // slots: name, argc, parameters, tag, flags
       5,    0,   52,    2, 0x0a /* Public */,
       6,    0,   53,    2, 0x0a /* Public */,
       7,    0,   54,    2, 0x08 /* Private */,
       8,    0,   55,    2, 0x08 /* Private */,
       9,    0,   56,    2, 0x08 /* Private */,
      10,    0,   57,    2, 0x08 /* Private */,

 // signals: parameters
    QMetaType::Void, 0x80000000 | 3,    4,

 // slots: parameters
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,
    QMetaType::Void,

       0        // eod
};

void SetUpWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    if (_c == QMetaObject::InvokeMetaMethod) {
        SetUpWidget *_t = static_cast<SetUpWidget *>(_o);
        Q_UNUSED(_t)
        switch (_id) {
        case 0: _t->settingsAccepted((*reinterpret_cast< const RecordingSettings(*)>(_a[1]))); break;
        case 1: _t->loadFromConfig(); break;
        case 2: _t->loadDefaults(); break;
        case 3: _t->onBrowseVideoDir(); break;
        case 4: _t->onRefreshCameras(); break;
        case 5: _t->onConfirmClicked(); break;
        case 6: _t->onCancelClicked(); break;
        default: ;
        }
    } else if (_c == QMetaObject::IndexOfMethod) {
        int *result = reinterpret_cast<int *>(_a[0]);
        {
            typedef void (SetUpWidget::*_t)(const RecordingSettings & );
            if (*reinterpret_cast<_t *>(_a[1]) == static_cast<_t>(&SetUpWidget::settingsAccepted)) {
                *result = 0;
                return;
            }
        }
    }
}

const QMetaObject SetUpWidget::staticMetaObject = {
    { &QWidget::staticMetaObject, qt_meta_stringdata_SetUpWidget.data,
      qt_meta_data_SetUpWidget,  qt_static_metacall, nullptr, nullptr}
};


const QMetaObject *SetUpWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SetUpWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_meta_stringdata_SetUpWidget.stringdata0))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int SetUpWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    } else if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<int*>(_a[0]) = -1;
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void SetUpWidget::settingsAccepted(const RecordingSettings & _t1)
{
    void *_a[] = { nullptr, const_cast<void*>(reinterpret_cast<const void*>(&_t1)) };
    QMetaObject::activate(this, &staticMetaObject, 0, _a);
}
QT_WARNING_POP
QT_END_MOC_NAMESPACE
