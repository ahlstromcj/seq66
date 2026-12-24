/*
 *  This file is part of seq66.
 *
 *  seq66 is free software; you can redistribute it and/or modify it under the
 *  terms of the GNU General Public License as published by the Free Software
 *  Foundation; either version 2 of the License, or (at your option) any later
 *  version.
 *
 *  seq66 is distributed in the hope that it will be useful, but WITHOUT ANY
 *  WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 *  FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 *  details.
 *
 *  You should have received a copy of the GNU General Public License along
 *  with seq66; if not, write to the Free Software Foundation, Inc., 59 Temple
 *  Place, Suite 330, Boston, MA  02111-1307  USA
 */

/**
 * \file          qt5_helpers.cpp
 *
 *  This module declares/defines some helpful macros or functions.
 *
 * \library       seq66 application
 * \author        Chris Ahlstrom
 * \date          2018-03-14
 * \updates       2026-12-23
 * \license       GNU GPLv2 or above
 *
 *  The items provided externally are:
 *
 *      -   qt_keystroke(). Returns an "ordinal" for Qt keystroke.
 *      -   qt_set_color(). Sets the color of a push-button.
 *      -   qt_set_icon(). Sets an icon for a push-button.
 *      -   qt_icon_theme(). Returns the name of the icon theme.
 *      -   qt_prompt_ok(). Does an OK/Cancel QMessageBox.
 *      -   qt().  Converts an std::sring to a QString.
 *      -   qt_set_layout_visibility(). Hide/show a layout and its children.
 *      -   qt_timer(). Encapsulates creating and starting a timer, with a
 *          callback given by a Qt slot-name.
 *      -   enable_combobox_item(). Handles the appearance of a combo box.
 *      -   fill_combobox(). Fills a combo box from a combolist.
 *      -   new_qaction(). Creates a menu action from text and an icon.
 *          Also sets font-size.Also could centralize internationalization.
 *      -   new_qmenu(). Similar.
 *      -   show_open_midi_file_dialog()
 *      -   show_import_midi_file_dialog()
 *      -   show_select_project_dialog()
 *      -   show_playlist_dialog()
 *      -   show_text_file_dialog()
 *      -   show_file_dialog()
 *      -   show_folder_dialog()
 *      -   show_file_select_dialog()
 *      -   show_filespec_select_dialog()
 */

#include "cfg/settings.hpp"             /* seq66::rc().home_config_dir...() */
#include "util/filefunctions.hpp"       /* seq66 file-name manipulations    */
#include "util/strfunctions.hpp"        /* seq66::toupper() and tolower     */
#include "qt5_helpers.hpp"              /* these cool helper functions!     */

/**
 *  We need a better option than getExistingDirectory(). We need to
 *  see hidden directories when exporting projects.
 */

#define SEQ66_SHOW_HIDDEN_DIRECTORIES

namespace seq66
{

/**
 *  This code is used in qslivekeys in order to get the list(s) of extended
 *  characters in the keymap module.
 */

static keystroke
qt_keystroke_test (QKeyEvent * event, keystroke::action act)
{
    unsigned kmods = static_cast<unsigned>(event->modifiers());
    eventkey k = event->key();
    ctrlkey ordinal = qt_modkey_ordinal(k, kmods);
    bool press = act == keystroke::action::press;
    keystroke t = keystroke(ordinal, press);
    std::string ktext = event->text().toStdString();
    std::string kname = t.name();
    std::string modifiers = modifier_names(kmods);
    unsigned scode = unsigned(event->nativeScanCode());     /* scan code    */
    unsigned kcode = unsigned(event->nativeVirtualKey());   /* key sym      */
    if (ktext.empty())
        ktext = kname;

    char tmp[128];
    snprintf
    (
        tmp, sizeof tmp,
        "Event key #0x%02x mod %s '%s' %s: scan 0x%x key 0x%x ord 0x%x",
        k, modifiers.c_str(), ktext.c_str(), press ? "press" : "release",
        scode, kcode, ordinal
    );
    (void) info_message(tmp);
    return keystroke(0, press);                 /* disable the key action   */
}

/**
 *  Given a keystroke from a Qt 5 GUI, this function returns an "ordinal"
 *  version of the keystroke.  Note that there are many keystrokes that can
 *  have the same event key value.  For example: Ctrl-a, Shift-a, and a.  In
 *  cases like that, we have to check the modifiers.
 *
 *  But the QKeyEvent::modifiers() function cannot always be trusted. The user
 *  can confuse it by pressing both Shift keys simultaneously and releasing
 *  one of them, for example.
 *
 *  We can also check the nativeVirtualKey() result for the event.  Even that
 *  can be fooled by a change in the keyboard encoding.  Yeesh! And on
 *  Windows, the native value is different from that of Linux for the arrow
 *  keys.
 *
 *  The qt_modkey_ordinal() function in the keymap module can use all these
 *  codes to try to figure out the proper ordinal to return.
 *
 * \param event
 *      The putative Qt 5 keystroke event.
 *
 * \param act
 *      Indicates if the keystroke action was a press or a release.
 *
 * \param testing
 *      If true (the default is false), then the lookup results are shown and
 *      the true keystroke is returned to be acted on.  We have a feeling
 *      we'll be looking at a more international key-maps in the future.
 *      To avoid problematic actions getting in the way of the test, call
 *      qt_keystroke_test() directly, as done in the qslivegrid class when
 *      SEQ66_KEY_TESTING is defined.
 *
 * \return
 *      Returns an object that makes the key event easier to use.  It needs to
 *      hold only the ordinal and whether the key was pressed or released.
 */

keystroke
qt_keystroke (QKeyEvent * event, keystroke::action act, bool testing)
{
    if (testing)
        (void) qt_keystroke_test(event, act);           /* show key details */

    unsigned kmods = static_cast<unsigned>(event->modifiers());
    eventkey k = event->key();
#if defined SEQ66_PLATFORM_WINDOWS
    ctrlkey ordinal = qt_modkey_ordinal(k, kmods, 0);
#else
    eventkey v = event->nativeVirtualKey();
    ctrlkey ordinal = qt_modkey_ordinal(k, kmods, v);
#endif
    bool press = act == keystroke::action::press;
    return keystroke(ordinal, press, kmods);
}

/**
 *  Get the color of a push-button as a string.
 */

std::string
qt_get_color (QPushButton * button)
{
    std::string result;
    if (not_nullptr(button))
    {
        QColor buttcolor = button->palette().color(QPalette::Button);
        char temp[16];
        int r, g, b, a;
        buttcolor.getRgb(&r, &g, &b, &a);
        snprintf(temp, sizeof temp, "#%02X%02X%02X%02X", a, r, g, b);
        result = temp;
    }
    return result;
}

/**
 *  Sets the color of a push-button. Code (now disabled) from qslivegrid.
 *
 * \param colorname
 *      The name of the color, preferably in the form "#AARRGGBB"; "AA" is
 *      quite often "FF".
 *
 * \param button
 *      Pointer to the button to color.
 *
 * \return
 *      Returns a string of the form "#AARRGGBB" denoting the original color
 *      of the button.
 */

std::string
qt_set_color (const std::string & colorname, QPushButton * button)
{
    std::string result;
    if (not_nullptr(button) && ! colorname.empty())
    {
        result = qt_get_color(button);

        QString qcolorname(qt(colorname));
        QPalette pal = button->palette();
        QColor c(qcolorname);
        pal.setColor(QPalette::Button, c);
        button->setAutoFillBackground(true); /* not needed: setFlat(true)   */
        button->setPalette(pal);
        button->update();
    }
    return result;
}

/**
 *  Clears the text of the QPushButton, and sets its icon to the pixmap given
 *  by the pixmap character array.
 *
 * \param pixmap_array
 *      Provides the character array representing the XPM pixmap.
 *
 * \param button
 *      Provides a pointer to the button to be cleared and to have its icon
 *      set.
 */

void
qt_set_icon (const char * pixmap_array [], QPushButton * button)
{
    if (not_nullptr_2(pixmap_array, button))
    {
        QPixmap pixmap(pixmap_array);
        QIcon icon;
        icon.addPixmap(pixmap, QIcon::Normal, QIcon::On);
        button->setText("");
        button->setIcon(icon);
    }
}

/**
 *  Gets the icon theme name.
 */

std::string
qt_icon_theme ()
{
    QString qs { QIcon::themeName() };
    return qs.toStdString();
}

/**
 *  Gets the applications style, i.e. theme.
 */

std::string
qt_style_theme (const QApplication & qapp)
{
    QString qs { qapp.style()->objectName() };
    return qs.toStdString();
}

/**
 *  Encapsulates a common conversion from C++ string to QString.
 */

QString
qt (const std::string & text)
{
    return QString::fromStdString(text);
}

/**
 *  In Qt6, x() and y() are deprecated for some reason. So we
 *  essentially duplicate the inline code here.
 */

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)

int
qt_mouse_x (QMouseEvent * ev)
{
    return qRound(ev->position().x());
}

int
qt_mouse_y (QMouseEvent * ev)
{
    return qRound(ev->position().y());
}

#else

int
qt_mouse_x (QMouseEvent * ev)
{
    return ev->x();
}
int
qt_mouse_y (QMouseEvent * ev)
{
    return ev->y();
}

#endif

/**
 *  Semi-recursive function to alter the visibility of all sub-items
 *  in a layout item.
 *
 *  Why not use a reference?
 */

void
qt_set_layout_visibility (QLayoutItem * item, bool visible)
{
    QWidget * widget { item->widget() };
    if (not_nullptr(widget))
        return widget->setVisible(visible);

    QLayout * layout { item->layout() };
    if (not_nullptr(layout))
    {
        for (int i = 0; i < layout->count(); ++i)
            qt_set_layout_visibility(layout->itemAt(i), visible);
    }
}

/**
 *  Disables the children of the layout. Disabling the layout itself
 *  collapses all the children to one line.
 */

void
qt_set_layout_enable (QLayout * layout, bool enable)
{
    for (int i = 0; i < layout->count(); ++i)
    {
        QLayoutItem * item { layout->itemAt(i) };
        if (not_nullptr(item))
        {
            QWidget * widget { item->widget() };
            if (not_nullptr(widget))
                widget->setEnabled(enable);
        }
    }
}

/**
 *  Provide an OK/Cancel prompt and return the result, true if Ok.
 */

bool
qt_prompt_ok
(
    const std::string & text,
    const std::string & info
)
{
    bool result { ! text.empty() };
    if (result)
    {
        QMessageBox temp;
        temp.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
        temp.setText(qt(text));
        temp.setInformativeText(qt(info));

        int choice { temp.exec() };
        result = choice == QMessageBox::Ok;
    }
    return result;
}

/**
 *  Provides an informative message box, no decision necessary.
 *
 *  Do we need to delete the message box here, or risk them accumulating?`
 *
 * \param self
 *      Usually provides the "this" pointer of the calling object.
 *
 * \param msg
 *      Provides the text to be shown.
 */

void
qt_info_box (QWidget * self, const std::string & msg)
{
    if (! msg.empty())
    {
        QMessageBox * mbox { new QMessageBox(self) };
        if (not_nullptr(mbox))
        {
            mbox->setText(qt(msg));
            mbox->setStandardButtons(QMessageBox::Ok);
            (void) mbox->exec();
            delete mbox;
        }
    }
}

/**
 *  Provides an informative error message box, no decision necessary.
 *  Qt::WA_DeleteOnClose?
 *
 * \param self
 *      Usually provides the "this" pointer of the calling object.
 *
 * \param msg
 *      Provides the text to be shown.
 */

void
qt_error_box (QWidget * self, const std::string & msg)
{
    QErrorMessage * mbox = new QErrorMessage(self);
    if (not_nullptr(mbox))
    {
        mbox->showMessage(qt(msg));
        (void) mbox->exec();
        delete mbox;
    }
}

/**
 *  Gets a string from the user. A very simple dialog.
 *
 * \param self
 *      Usually provides the "this" pointer of the calling object.
 *
 * \param title
 *      Provides the title of the input dialog.
 *
 * \param label
 *      Provides a label for the edit line.
 *
 * \param text
 *      Provides the default text to be shown in the edit line.
 *      The default value is an empty string.
 *
 * \return
 *      Returns the entered string, or an empty string if Cancel is
 *      selected.
 */

std::string
qt_get_string
(
    QWidget * self,
    const std::string & title,
    const std::string & label,
    const std::string & text
)
{
    QString qtext = QInputDialog::getText               /* static function  */
    (
        self, qt(title), qt(label), QLineEdit::Normal, qt(text)
    );
    return qtext.toStdString();
}

/**
 *  Creates a QTimer in a consistent manner.
 */

QTimer *
qt_timer
(
    QObject * self,
    const std::string & name,
    int redraw_factor,
    const char * slotname
)
{
    QTimer * result = new QTimer(self);
    if (not_nullptr(result))
    {
        int interval = redraw_factor * usr().window_redraw_rate();

#if defined SHOW_TIMER_CREATION         /* this has been well vetted, quiet */
        if (rc().investigate())
        {
            std::string msg = "Timer '";
            msg += name;
            msg += "' created at rate ";
            msg += std::to_string(interval);
            msg += " for slot ";
            msg += slotname;
            (void) debug_message(msg);
        }
#endif

        result->setInterval(interval);
        QMetaObject::Connection c =
            QObject::connect(result, SIGNAL(timeout()), self, slotname);

        if (bool(c))
            result->start();
        else
            error_message("Connection invalid");
    }
    else
    {
        std::string msg = "Could not create timer '";
        msg += name;
        msg += "'";
        error_message(msg);
    }
    return result;
}

/**
 *  Helper for handling enabled/disabled items in a combo-box
 */

void
enable_combobox_item (QComboBox * box, int index, bool enabled)
{
    QStandardItemModel * m = qobject_cast<QStandardItemModel *>(box->model());
    QStandardItem * item = m->item(index);
    if (not_nullptr(item))
    {
        if (enabled)
            item->setFlags(item->flags() | Qt::ItemIsEnabled);
        else
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);
    }
    else
    {
        std::string data = "index ";
        data += std::to_string(index);
        error_message("null combobox item", data);
    }
}

void
set_combobox_item
(
    QComboBox * box, int index,
    const std::string & text
)
{
    QStandardItemModel * m = qobject_cast<QStandardItemModel *>(box->model());
    QStandardItem * item = m->item(index);
    if (not_nullptr(item))
    {
        item->setText(qt(text));
    }
}

/**
 *  Populates the MIDI Channel combo-box with the number and names of each
 *  channel.  This action is needed at startup of the seqedit window, and when
 *  the user changes the active buss for the sequence.
 *
 *  When the output buss or channel are changed, we get the 16 "channels" from
 *  the new buss's definition, get the corresponding instrument, and load its
 *  name into this midich popup.  Then we need to go to the instrument/channel
 *  that has been selected, and repopulate the event menu with that item's
 *  controller values/names.
 *
 * \param combo
 *      Provides the QComboBox to be filled.
 *
 * \param buss
 *      The new value for the buss from which to get the [user-instrument-N]
 *      settings in the [user-instrument-definitions] section.
 *
 * \param ch
 *      Provides the channel to be automatically selected. Ranges from
 *      0 to 16.
 *
 * \param add_free
 *      If true (which is the default), then add a last entry "Free"
 *      to indicate no channel is assigned.
 *
 * \return
 *      Returns true if successful. Always successful.
 */

bool
populate_midich_combo
(
    QComboBox * combo,
    int buss, int ch,
    bool add_free
)
{
    bool result { false };
    tokenization chlist;
    for (int channel = 0; channel <= c_midichannel_max; ++channel)
    {
        char b[4];                                      /* 2 digits or less */
        snprintf(b, sizeof b, "%d", channel + 1);
        std::string name = std::string(b);
        if (channel == c_midichannel_max)               /* i.e. 16          */
        {
            if (add_free)
            {
                name = "Free";
                chlist.push_back(name);
            }
        }
        else
        {
            std::string s = usr().instrument_name(buss, channel);
            if (! s.empty())
            {
                name += " [";
                name += s;
                name += "]";
            }
            chlist.push_back(name);
        }
        result = true;
    }
    if (result)
    {
        combolist cl { chlist };
        result = fill_combobox(combo, cl);
        if (result)
        {
            if (is_null_channel(ch))
                ch = c_midichannel_max;

            combo->setCurrentIndex(ch);
        }
    }
    return result;
}

/**
 *  Helper to fill a combo-box.  Also sets the current index, and can bracket
 *  each line-item with optional prefix and suffix text.
 *
 * \param box
 *      Provides the QComboBox to be filled.
 *
 * \param clist
 *      The list of combo-box string entries.
 *
 * \param value
 *      A string value to tack onto each entry. The default is an
 *      empty string.
 *
 * \param prefix
 *      A string to prepend to each item in the list. The default is an
 *      empty string.
 *
 * \param suffix
 *      A string to append to each item in the list. The default is an
 *      empty string.
 *
 * \return
 *      Returns true if the list could be filled.
 */

bool
fill_combobox
(
    QComboBox * box,
    const combolist & clist,
    const std::string & value,
    const std::string & prefix,
    const std::string & suffix
)
{
    bool result = false;
    int count = clist.count();
    if (count > 0)
    {
        box->clear();
        for (int i = 0; i < count; ++i)
        {
            std::string item = clist.at(i);
            if (! item.empty())
            {
                bool nopadding = clist.use_current() && i == 0;
                bool addpadding = (item != "-") && ! nopadding;
                if (addpadding)
                {
                    if (! prefix.empty())   /* for example, "1/" for widths */
                        item = prefix + item;

                    if (! suffix.empty())
                        item = item + suffix;
                }
                result = true;
                if (item == "-")
                {
                    box->insertSeparator(8);
                }
                else
                {
                    QString text = qt(item);
                    box->insertItem(i, text);
                }
            }
        }
        if (result)
        {
            if (! value.empty())
            {
                std::string fullvalue = prefix;
                fullvalue += value;
                fullvalue += suffix;
                clist.current(fullvalue);
                box->setCurrentText(qt(fullvalue));
            }
            else
                box->setCurrentIndex(0);
        }
    }
    return result;
}

/**
 *  Sets the value in an integer spin-box without causing it to trigger
 *  an event.
 */

void
set_spin_value (QSpinBox * spin, int value)
{
    spin->blockSignals(true);
    spin->setValue(value);
    spin->blockSignals(false);
}

/**
 *  Handles versioning issue in creating a menu action. Earlier versions
 *  required a QMenu pointer even if null.
 *
 *  We could add tr() to the text parameter.
 */

QAction *
new_qaction
(
    const std::string & text,
    const QIcon & micon,
    int fontsize
)
{
    QString mlabel(qt(text));
#if defined QT_VERSION_L5
    QAction * result = new (std::nothrow) QAction(micon, mlabel, nullptr);
#else
    QAction * result = new (std::nothrow) QAction(micon, mlabel);
#endif
    if (fontsize > 0 && not_nullptr(result))
    {
        QFont f { result->font() };
        f.setPointSize(fontsize);
        result->setFont(f);
    }
    return result;
}

/**
 *  Prevents cluttering the code with "new (std::nothrow)"; we generally
 *  prefer to check pointers (or let the app crash) in the Qt code.
 *
 *  We could add tr() to the text parameter.
 */

QAction *
new_qaction
(
    const std::string & text,
    QObject * parent,
    int fontsize
)
{
    if (text.empty())
    {
        return new (std::nothrow) QAction(parent);
    }
    else
    {
        QString mlabel(qt(text));
        QAction * result = new (std::nothrow) QAction(mlabel, parent);
        if (fontsize > 0 && not_nullptr(result))
        {
            QFont f { result->font() };
            f.setPointSize(fontsize);
            result->setFont(f);
        }
        return result;
    }
}

QMenu *
new_qmenu
(
    const std::string & text,
    QWidget * parent,
    int fontsize
)
{
    if (text.empty())
    {
        return new (std::nothrow) QMenu(parent);
    }
    else
    {
        QString mlabel(qt(text));
        QMenu * result = new (std::nothrow) QMenu(mlabel, parent);
        if (fontsize > 0 && not_nullptr(result))
        {
            QFont f { result->font() };
            f.setPointSize(fontsize);
            result->setFont(f);
            result->setEnabled(true);
        }
        return result;
    }
}

#if defined SEQ66_INSTALL_SCROLL_FILTER

/**
 *  To be called by the monitoring object.
 *
 *      QWidget * monitor = parentWidget(); // ui->dataScrollArea
 *      m_scrollArea->viewport()->installEventFilter(monitor);
 *      m_scrollArea->horizontalScrollBar()->installEventFilter(monitor);
 *      if event->type() == QEvent::ShortcutOverride &&
 *          obj == myparent->verticalScrollBar()
 *
 *          QKeyEvent keyEvent = static_cast<QKeyEvent>(event);
 *          if(obj == keyEvent->key() == Qt::Key_Up)
 *          {
 *              m_scrollArea->verticalScrollBar()->setEnabled(false);
 *              std::cout<<" Up "<<std::endl;
 *          }
 */

bool
install_scroll_filter (QWidget * monitor, QScrollArea * target)
{
    bool result = not_nullptr(monitor);
    if (result)
    {
        target->viewport()->installEventFilter(monitor);
        target->horizontalScrollBar()->installEventFilter(monitor);
        target->verticalScrollBar()->installEventFilter(monitor);
    }
    return result;
}

#endif

/**
 *  For internal usage.
 */

static const char *
midi_wrk_wildcards ()
{
    static const char * const s_wildcards =
        "MIDI/WRK (*.midi *.mid *.MID *.wrk *.WRK);;"
        "MIDI (*.midi *.mid *.MID);;WRK (*.wrk *.WRK);;All files (*)"
        ;
    return s_wildcards;
}

/**
 *  Shows the "Open" file dialog.
 *
 * \param [inout] selectedfile
 *      A return value for the chosen file and path.  If not-empty when the
 *      call is made, show the user that directory instead of the last-used
 *      directory.
 *
 * \return
 *      Returns true if the returned path can be used.
 */

bool
show_open_midi_file_dialog (QWidget * parent, std::string & selectedfile)
{
    return show_file_dialog
    (
        parent, selectedfile, "Open MIDI/WRK file", midi_wrk_wildcards(),
        OpeningFile, NormalFile
    );
}

bool
show_import_midi_file_dialog (QWidget * parent, std::string & selectedfile)
{
    std::string caption = "Import MIDI File into Current Set";
    return show_file_dialog
    (
        parent, selectedfile, caption, midi_wrk_wildcards(),
        OpeningFile, NormalFile
    );
}

/**
 *  This function allows one to select an 'rc' file.
 */

bool
show_select_project_dialog
(
    QWidget * parent,
    std::string & selecteddir,
    std::string & selectedfile
)
{
    std::string filter = "Config (*.rc);;All files (*)";
    std::string caption = "Select Project Configuration";
    std::string selection;
    bool result = show_file_dialog
    (
        parent, selection, caption, filter, OpeningFile, ConfigFile
    );
    if (result)
    {
        std::string dir;
        std::string file;
        result = filename_split(selection, dir, file);
        if (result)
        {
            selecteddir = dir;
            selectedfile = file;
        }
    }
    if (! result)
    {
        selecteddir.clear();
        selectedfile.clear();
    }
    return result;
}

/**
 *  Shows the "Open" play-list dialog.
 *
 * \param parent
 *      Provides the parent widget of this dialog.
 *
 * \param [inout] selectedfile
 *      A return value for the chosen file and path.  If not-empty when the
 *      call is made, show the user that directory instead of the home
 *      configuration directory.  Callers should just provide the base-name of
 *      the file when saving a file under session management!  For opening a
 *      file, not a big deal.
 *
 * \param saving
 *      Indicates saving versus opening the file. The two values are:
 *
 *          -   SavingFile = true
 *          -   OpeningFile = false
 *
 * \return
 *      Returns true if the returned path can be used.
 */

bool
show_playlist_dialog (QWidget * parent, std::string & selectedfile, bool saving)
{
    std::string filter = "Playlist (*.playlist);;All files (*)";
    std::string caption = saving ?
        "Save play-lists file" : "Open play-lists file";

    return show_file_dialog
    (
        parent, selectedfile, caption, filter, saving, ConfigFile, ".playlist"
    );
}

bool
show_text_file_dialog (QWidget * parent, std::string & selectedfile)
{
    return show_file_dialog
    (
        parent, selectedfile, "Save text file",
        "Text (*.txt *.text);;All (*)", SavingFile, NormalFile, ".text"
    );
}

bool
show_exe_file_dialog (QWidget * parent, std::string & selectedfile)
{
#if defined SEQ66_PLATFORM_WINDOWS
    std::string ext = ".exe";
    std::string filter = "Executables (*.exe);;All files (*)";
#else
    std::string ext = "";
    std::string filter = "Executables (*);;All files (*)";
#endif
    return show_file_dialog
    (
        parent, selectedfile, "Open executable file",
        filter, OpeningFile, NormalFile, ext
    );
}

/**
 *  Meant to handle many more situations. For a good example, see
 *  show_import_midi_file_dialog(), which uses only the first four
 *  parameters, the last being this filter-list:
 *
 *      "MIDI/WRK (*.midi *.mid *.MID *.wrk *.WRK);;"
 *      "MIDI (*.midi *.mid *.MID);;WRK (*.wrk *.WRK);;All files (*)"
 *
 *
 * QString QFileDialog::getSaveFileName
 * (
 *     QWidget * parent = nullptr,
 *     const QString & caption = QString(),
 *     const QString & dir = QString(),
 *     const QString & filter = QString(),
 *     QString * selectedFilter = nullptr,
 *     QFileDialog::Options options = Options()
 * )
 *
 * Useful QFileDialog::Options:
 *
 *  QFileDialog::ShowDirsOnly
 *  QFileDialog::DontConfirmOverwrite
 *
 * \param parent
 *      The owner of this dialog.
 *
 * \param [inout] selectedfile
 *      The initial file option and the final selected file option.
 *
 * \param prompt
 *      The string to show in the caption. Defaults to "".
 *
 * \param filterlist
 *      The types of files (file extensions) that can be selected. Defaults to
 *      "".
 *
 * \param saving
 *      indicates if the dialog is meant for saving a file. The constants
 *      that apply are SavingFile (true) and OpeningFile (false).
 *      If the former, we call QFileDialog::getSaveFileName().
 *      If the latter, we call QFileDialog::getOpenFileName().
 *      Defaults to false.
 *
 * \param forceconfig
 *      Indicates if the dialog is meant for a configuration file. The
 *      constants that apply are ConfigFile (true) and NormalFile (false).
 *      forceconfig selects either rc().home_config_directory() or selectedfile.
 *      Defaults to false.
 *
 * \param extension
 *      The main extension that applies. Defaults to "".
 *
 * \param promptoverwrite
 *      If true, a prompt for an overwrite operation is shown. Defaults to
 *      true.
 */

bool
show_file_dialog
(
    QWidget * parent,
    std::string & selectedfile,
    const std::string & prompt,
    const std::string & filterlist,
    bool saving,
    bool forceconfig,
    const std::string & extension,
    bool promptoverwrite
)
{
    bool result = false;
    std::string d = forceconfig ? rc().home_config_directory() : selectedfile ;
    if (selectedfile.empty())
    {
        /* nothing to do (yet) */
    }
    else
    {
        if (name_has_path(selectedfile) && forceconfig)
        {
            if (file_is_directory(selectedfile))
            {
                /* Keep the home configuration directory */
            }
            else
            {
                /*
                 *  Pull out the file-name and prepend the home configuration
                 *  directory.
                 */

                std::string fullpath = selectedfile;
                std::string path;
                std::string basename;
                (void) filename_split(fullpath, path, basename);
                d = filename_concatenate(d, basename);
            }
        }
    }

    std::string p = prompt;
    if (p.empty())
        p = saving ? "Save file" : "Open file" ;

    std::string f = filterlist;
    if (f.empty())
        f = "All files (*)";

    QString file;
    QString folder = qt(d);
    QString caption = qt(p);
    QString filters = qt(f);
    QString * selfilter = nullptr;
    QFileDialog::Options options;   /* what's the default? Options(); */
    if (saving)
    {
        if (! promptoverwrite)
            options = QFileDialog::DontConfirmOverwrite;

        file = QFileDialog::getSaveFileName
        (
            parent, caption, folder, filters, selfilter, options
        );
    }
    else
    {
        file = QFileDialog::getOpenFileName
        (
            parent, caption, folder, filters, selfilter, options
        );
    }
    result = ! file.isEmpty();
    if (result)
    {
        selectedfile = file.toStdString();

        std::string ext = file_extension(selectedfile);
        if (saving && ext.empty() && ! extension.empty())
            selectedfile = file_extension_set(selectedfile, extension);

        file_message(saving ? "Save" : "Open", selectedfile);
    }
    return result;
}

/**
 *  To be used simply for getting file-names. It returns both the full path
 *  to the file, including the base-name, plus the base-name of the file.
 *
 *  Compare to show_select_project_dialog().
 *
 * \param parent
 *      The owner of this dialog.
 *
 * \param extension
 *      The file-extension of interest. If empty, all files are shown.
 *      It should include the '.'; if not, then it is used as a filter,
 *      like the following example:
 *
 *      "Map files (*.drums *.notemap);;Drums (*.drums)"
 *
 *      ;;All files (*) is also appended in this case.
 *
 * \param [inout] selecteddir
 *      The initial path and the final selected path. This is the starting
 *      point for the file dialog.
 *
 * \param [inout] selectedfile
 *      The base name, nicely laid on a platter for the caller.
 *
 * \return
 *      Returns true if the in-out parameters can be used.
 */

bool
show_file_select_dialog
(
    QWidget * parent,
    const std::string & extension,
    std::string & selecteddir,
    std::string & selectedfile
)
{
    std::string selection;
    std::string caption = "Select a File";
    std::string ext;
    std::string filter;
    if (extension.empty())
    {
        filter = "All files (*)";
    }
    else
    {
        if (extension[0] == '.')
        {
            std::string e_no_dot { extension.substr(1) };
            filter = capitalize(e_no_dot);
            filter += " (*";
            filter += tolower(extension);
            filter += ")";
            filter += ";;All files (*)";
        }
        else
        {
            filter += extension;
            filter += ";;All files (*)";
        }
    }

    bool result = show_file_dialog
    (
        parent, selection, caption, filter, OpeningFile, ConfigFile
    );
    if (result)
    {
        std::string dir;
        std::string file;
        result = filename_split(selection, dir, file);
        if (result)
        {
            selecteddir = dir;
            selectedfile = file;
        }
    }

    /*
     * Hmmmm, do we really want to clear these?
     */

    if (! result)
    {
        selecteddir.clear();
        selectedfile.clear();
    }
    return result;
}

/**
 * The same as show_file_select_dialog(), except that it concatenates
 * the directory and filename, and returns the full file-specification
 * instead of the separate path and file-name.
 *
 * \param parent
 *      The owner of this dialog.
 *
 * \param extensions
 *      See show_file_select_dialog().
 *
 * \return
 *      Returns the full file-specification selected, or an empty string
 *      if not successful.
 */

std::string
show_filespec_select_dialog
(
    QWidget * parent,
    const std::string & extension
)
{
    std::string result;
    std::string selecteddir;
    std::string selectedfile;
    bool ok
    {
        show_file_select_dialog(parent, extension, selecteddir, selectedfile)
    };
    if (ok)
        result = filename_concatenate(selecteddir, selectedfile);

    return result;
}

/**
 *  This dialog is meant to allow the user to select a directory instead
 *  of typing it.
 */

bool
show_folder_dialog
(
    QWidget * parent,
    std::string & selectedfolder,
    const std::string & prompt,
    bool forcehome
)
{
    bool result = false;
    std::string d = forcehome ? rc().home_config_directory() : selectedfolder ;
    if (d.empty())
    {
        /* nothing extra to do (yet) */
    }
    else
    {
        bool badpath = ! name_has_path(d);
        if (! badpath)
            badpath = ! file_is_directory(d);

        if (badpath)
            d.clear();
    }

    QString qprompt = qt(prompt);
    QString folder = qt(d);

#if defined SEQ66_SHOW_HIDDEN_DIRECTORIES
    QFileDialog dialog(parent, qprompt, folder);
    dialog.setFileMode(QFileDialog::Directory);
    dialog.setViewMode(QFileDialog::Detail);
    dialog.setFilter(QDir::AllDirs | QDir::Hidden | QDir::NoDotAndDotDot);
    folder.clear();
    if (dialog.exec())
    {
        QStringList fnames = dialog.selectedFiles();
        if (! fnames.isEmpty())
            folder = fnames.first();
    }
#else
    folder = QFileDialog::getExistingDirectory
    (
        parent, qprompt, folder, QFileDialog::ShowDirsOnly
    );
#endif
    result = ! folder.isEmpty();
    if (result)
    {
        selectedfolder = folder.toStdString();
        file_message("Choosing", selectedfolder);
    }
    return result;
}

/**
 *  For issue #114, we want to append the keystroke as configured to the
 *  tool-tip.
 *
 * \param widget
 *      The QWidget whose tool-tip we want to modify.
 *
 * \param keyname
 *      The name of the key as provided by the caller. (We could change
 *      this parameter to an automation action that can be looked up here
 *      instead.)
 *
 * \param duration
 *      Provides the tool-tip duration in milliseconds.  If -1 (the default),
 *      then duration depends on the length of the tool-tip (and this is still
 *      a bit too short.
 */

void
tooltip_with_keystroke
(
    QWidget * widget,
    const std::string & keyname,
    int duration
)
{
    if (! keyname.empty())
    {
        QString qtip = widget->toolTip();
        std::string tip = qtip.toStdString();
        if (tip.empty())
        {
            tip = "Key " + keyname;
        }
        else
        {
            tip += " [ ";
            tip += keyname;
            tip += " ]";
        }
        qtip = qt(tip);
        widget->setToolTip(qtip);
        widget->setToolTipDuration(duration);
    }
}

void
tooltip_for_filename
(
    QLineEdit * lineedit,
    const std::string & filespec,
    int duration
)
{
    if (filespec.empty())
    {
        lineedit->setToolTip("No file");
    }
    else
    {
        std::string base = filename_base(filespec);
        QString filename = qt(filespec);
        QString basename = qt(base);
        lineedit->setToolTip(filename);
        lineedit->setToolTipDuration(duration);
        lineedit->setText(basename);
    }
}

/**
 *  A generic tooltip, meant for use in canvas such as a piano roll.
 */

void
generic_tooltip
(
    QWidget * widget,
    const std::string & tiptext,
    int x, int y,
    int msduration
)
{
    QPoint p{x, y};
    QString qtip{qt(tiptext)};
    QRect qr{};
    QToolTip::showText(p, qtip, widget, qr, msduration);
}

/**
 *  Makes it easier to check a QLineEdit for empty text [QString::isEmpty() as
 *  opposed to QString::isNull()].
 */

bool
is_empty (const QLineEdit * lineedit)
{
    const QString qs = lineedit->text();
    std::string text = qs.toStdString();
    return text.empty();
}

/**
 *  Changes the color of the label text. Meant for usage with HTML
 *  links only, for now.
 *
 * \param qlabel
 *
 *      The QLabel to be modified.
 *
 * \param newcolor
 *
 *      The new color to replace the "#0000ff;" in the label. It
 *      must include the "#" and ";".`
 *
 * \return
 *      Returns true if the color was found and changed.
 */

bool
qlabel_change_color (QLabel * qlabel, const std::string & color)
{
    bool result { false };
    QString qlabeltext { qlabel->text() };
    std::string label { qlabeltext.toStdString() };
    std::string::size_type hashpos { label.find_first_of("#") };
    if (hashpos != std::string::npos)
    {
        std::string::size_type semipos
        {
            label.find_first_of(";", hashpos)
        };
        if (semipos != std::string::npos && semipos > hashpos)
        {
            std::size_t count { semipos - hashpos + 1 };
            label.replace(hashpos, count, color);
            qlabel->setTextFormat(Qt::RichText);
            qlabel->setText(qt(label));
            result = true;
        }
    }
    return result;
}

}               // namespace seq66

/*
 * qt5_helpers.cpp
 *
 * vim: sw=4 ts=4 wm=4 et ft=cpp
 */

