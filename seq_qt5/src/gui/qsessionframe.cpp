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
 * \file          qsessionframe.cpp
 *
 *  This module declares/defines the base class for the main window.
 *
 * \library       seq66 application
 * \author        Chris Ahlstrom
 * \date          2020-08-24
 * \updates       2026-12-10
 * \license       GNU GPLv2 or above
 *
 */

#include "os/daemonize.hpp"             /* seq66::signal_for_restart()      */
#include "util/filefunctions.hpp"       /* seq66::shorten_file_spec()       */
#include "util/strfunctions.hpp"        /* seq66::int_to_string()           */
#include "qsessionframe.hpp"            /* seq66::qsessionframe, this class */
#include "qsmainwnd.hpp"                /* seq66::qsmainwnd                 */
#include "qt5_helpers.hpp"              /* seq66::qt(), qt_set_icon() etc.  */
#include "ui_qsessionframe.h"

namespace seq66
{

/**
 *  Limits for showing macro bytes in the combo-box and the file
 *  line-edits.
 */

static const int c_macro_byte_max   { 18 };
static const int c_path_length_max  { 60 };

/**
 *  Principle constructor.
 */

qsessionframe::qsessionframe
(
    performer & p,
    qsmainwnd * mainparent,
    QWidget * parent
) :
    QFrame                  (parent),
    performer::callbacks    (p),
    ui                      (new Ui::qsessionframe),
    m_main_window           (mainparent),
    m_performer             (p),
    m_current_track         (0),
    m_current_text_number   (0),
    m_track_high            (p.sequence_high()),
    m_macro_name            ()
{
    ui->setupUi(this);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->sessionManagerNameText->setEnabled(false);
    ui->sessionNameText->setEnabled(false);
    ui->sessionUrlText->setEnabled(false);
    ui->displayNameText->setEnabled(false);
    ui->clientIdText->setEnabled(false);
    ui->songPathText->setEnabled(false);
    ui->lineEditLastUsedDir->setEnabled(false);
    ui->lineEditLastUsedDir->setText(qt(rc().last_used_dir()));
    session_log_file(usr().option_logfile());
    connect
    (
        ui->lineEditLogFile, SIGNAL(editingFinished()),
        this, SLOT(slot_log_file())
    );

    QIcon icon = QIcon::fromTheme("edit-clear", QIcon(":/images/icon"));
    ui->pushButtonLogFileClear->setIcon(icon);
    connect
    (
        ui->pushButtonLogFileClear, SIGNAL(clicked(bool)),
        this, SLOT(slot_log_file_clear())
     );
    ui->pushButtonReload->setEnabled(false);
    connect
    (
        ui->pushButtonReload, SIGNAL(clicked(bool)),
        this, SLOT(slot_flag_reload())
    );
    populate_macro_combo();
    reload_song_info();
    connect
    (
        ui->plainTextSongInfo, SIGNAL(textChanged()),
        this, SLOT(slot_songinfo_change())
    );
    ui->pushButtonSaveInfo->setEnabled(false);
    connect
    (
        ui->pushButtonSaveInfo, SIGNAL(clicked(bool)),
        this, SLOT(slot_save_info())
    );
    sync_track_label();

    /*
     * Track (pattern) spin-box.
     */

    ui->spinBoxTrackNumber->setEnabled(true);
    ui->spinBoxTrackNumber->setReadOnly(false);
    ui->spinBoxTrackNumber->setRange(0, m_track_high - 1);
    ui->spinBoxTrackNumber->setValue(0);
    connect
    (
        ui->spinBoxTrackNumber, SIGNAL(valueChanged(int)),
        this, SLOT(slot_track_number(int))
    );

#if defined ALLOW_TRACK_NUMBER_EDIT         // maybe later
    connect
    (
        ui->spinBoxTrackNumber, SIGNAL(textChanged(const QString &)),
        this, SLOT(slot_edit_track_number())
    );
#endif
    perf().enregister(this);                                /* notification */
}

qsessionframe::~qsessionframe()
{
    perf().unregister(this);
    delete ui;
}

void
qsessionframe::sync_track_label ()
{
    std::string tlabel = "Song Info ";
    if (m_current_track > 0)
    {
        tlabel = "Track Info ";
        tlabel += std::to_string(int(m_current_track));
    }
    ui->labelTrackInfo->setText(qt(tlabel));
}

void
qsessionframe::sync_track_high ()
{
    int high = int(perf().sequence_high());
    if (m_track_high != high)
    {
        bool reduced = m_track_high < high;
        m_track_high = high;
        if (reduced)
        {
            m_current_track = high - 1;
            ui->spinBoxTrackNumber->setValue(high - 1);
            sync_track_label();
        }
        ui->spinBoxTrackNumber->setMaximum(high - 1);
    }
}

void
qsessionframe::enable_reload_button (bool flag)
{
    ui->pushButtonReload->setEnabled(flag);
}

void
qsessionframe::slot_flag_reload ()
{
    signal_for_restart();           /* warnprint("Session reload request"); */
}

/**
 *  Also gets the characters remaining after translation to encoded
 *  MIDI bytes.  Too slow?
 */

void
qsessionframe::slot_songinfo_change ()
{
    QString qtex = ui->plainTextSongInfo->toPlainText();
    std::string text = string_to_midi_bytes(qtex.toStdString());
    size_t remainder = c_meta_text_limit - text.size();
    std::string rem = int_to_string(int(remainder));
    ui->labelCharactersRemaining->setText(qt(rem));
    ui->pushButtonSaveInfo->setEnabled(true);
}

void
qsessionframe::slot_save_info ()
{
    QString qtex = ui->plainTextSongInfo->toPlainText();
    std::string text = string_to_midi_bytes
    (
        qtex.toStdString(), c_meta_text_limit
    );
    perf().song_info(text, m_current_track);
    ui->pushButtonSaveInfo->setEnabled(false);
}

void
qsessionframe::slot_track_number (int trk)
{
    sync_track_high();                  /* adjust the maximum value         */
    if (trk != m_current_track)
    {
        if (trk == 0)
        {
            reload_song_info();         /* track zero is treated specially  */
        }
        else
        {
            bool nextmatch = false;
            seq66::event e;
            std::string trkinfo;
            if (trk == 0)
            {
                e = perf().get_track_info_event(trk, nextmatch);
                trkinfo = e.get_text();
            }
            else
            {
                trkinfo = perf().get_all_track_text(trk);
            }
            if (trkinfo.empty())
            {
                ui->plainTextSongInfo->document()->setPlainText("*No text*");
                ui->pushButtonSaveInfo->setEnabled(false);
            }
            else
            {
                size_t remainder = c_meta_text_limit - trkinfo.size();
                std::string rem = int_to_string(int(remainder));
                ui->plainTextSongInfo->document()->setPlainText(qt(trkinfo));
                ui->labelCharactersRemaining->setText(qt(rem));
                ui->pushButtonSaveInfo->setEnabled(false);
            }
        }
    }
    m_current_track = trk;
    sync_track_label();
}

/*
 * New song-info edit control and the characters-remaining label.
 * Tricky, when getting the song info from the performer, it is already
 * in normal string format.
 *
 * std::string songinfo = midi_bytes_to_string(perf().song_info());
 */

void
qsessionframe::reload_song_info ()
{
    std::string songinfo = perf().song_info();
    size_t remainder = c_meta_text_limit - songinfo.size();
    std::string rem = int_to_string(int(remainder));
    ui->plainTextSongInfo->document()->setPlainText(qt(songinfo));
    ui->labelCharactersRemaining->setText(qt(rem));
    ui->pushButtonSaveInfo->setEnabled(false);
}

/**
 * Compare this function to qrpnframe::populate_macro_combo().
 */

void
qsessionframe::populate_macro_combo ()
{
    tokenization names { perf().macro_names() };
    bool macrosactive { perf().macros_active() };
    if (macrosactive)
        macrosactive = ! names.empty();

    if (macrosactive)
    {
        int counter { 0 };
        int firstenabled { -1 };
        ui->macroComboBox->clear();
        for (const auto & name : names)
        {
            if (name.empty())
            {
                continue;                       /* not break! */
            }
            else
            {
                midibytes mbytes = perf().macro_bytes(name);
                std::string bs = midi_bytes_string(mbytes, c_macro_byte_max);
                std::string combined = name;
                bool enabled = ! mbytes.empty();
                if (enabled)
                {
                    enabled = name != "header" && name != "footer";
                    if (enabled && firstenabled == (-1))
                        firstenabled = counter;
                }

                combined += ": ";
                combined += bs;
                QString combotext(qt(combined));
                ui->macroComboBox->insertItem(counter, combotext);
                enable_combobox_item(ui->macroComboBox, counter, enabled);
                ++counter;
            }
        }
        if (firstenabled != (-1))
            ui->macroComboBox->setCurrentIndex(firstenabled);

        connect
        (
            ui->macroComboBox, SIGNAL(currentTextChanged(const QString &)),
            this, SLOT(slot_macro_pick(const QString &))
        );

        /*
         * Populate the buss combo box.
         */

        const clockslist & opm = output_port_map();
        mastermidibus * mmb = perf().master_bus();
        ui->bussComboBox->addItem("Ctrl Out");    /* the default */
        if (not_nullptr(mmb))
        {
            int buses = opm.active() ? opm.count() : mmb->get_num_out_buses() ;
            for (int b = 0; b < buses; ++b)
            {
                e_clock ec;
                std::string busname;

                /*
                 * ca 2026-12-08. Pass true to use the alias, if present.
                 */

                bool ok
                {
                    perf().ui_get_clock
                    (
                        bussbyte(b), ec, busname, portname::brief
                    )
                };
                if (ok)
                {
                    ui->bussComboBox->addItem(qt(busname));
                    if (port_unusable(ec))
                        enable_combobox_item(ui->bussComboBox, b + 1, false);
                }
            }

            /*
             * If midi-control-out is disabled, disable item 0 and select the
             * first active buss item.
             */

            midicontrolout & mco { perf().midi_control_out() };
            bool noctrl { ! mco.is_enabled() };
            if (noctrl)
                enable_combobox_item(ui->bussComboBox, 0, false);

            /*
             * Buss combo-box.  If we set a buss, we have to add
             * 1 to it to allow for the "Ctrl Out" entry.
             */

            connect
            (
                ui->bussComboBox, SIGNAL(currentIndexChanged(int)),
                this, SLOT(slot_midi_buss(int))
            );
        }

        /*
         * Send and Delete buttons.
         */

        connect
        (
            ui->pushButtonMacroSend, SIGNAL(clicked(bool)),
            this, SLOT(slot_macro_send())
        );
        connect
        (
            ui->pushButtonMacroDelete, SIGNAL(clicked(bool)),
            this, SLOT(slot_macro_delete())
        );
    }

    ui->checkBoxMacrosActive->setChecked(macrosactive);
    connect
    (
        ui->checkBoxMacrosActive, SIGNAL(clicked(bool)),
        this, SLOT(slot_macros_active())
    );
    ui->bussComboBox->setEnabled(true);
    if (macrosactive)
    {
        // anything?
    }
    else
    {
        ui->checkBoxMacrosActive->setChecked(false);
//      ui->macroComboBox->setEnabled(false);
        ui->bussComboBox->setEnabled(false);
//      if (names.empty())
//          ui->checkBoxMacrosActive->setEnabled(false);
    }

    /*
     * The user should not have run-time control over this.
     *
     * Why?
     *
     * ui->checkBoxMacrosActive->setEnabled(false);
     */
}

void
qsessionframe::slot_macros_active()
{
    bool active = ui->checkBoxMacrosActive->isChecked();
    perf().macros_active(active);
    rc().midi_control_active(active);               /* ca 2026-10-09        */
    ui->macroComboBox->setEnabled(active);
    ui->bussComboBox->setEnabled(active);           /* ca 2026-10-09        */
    rc().auto_ctrl_save(true);
    rc().auto_rc_save(true);                        /* ca 2026-10-09        */
    ui->pushButtonReload->setEnabled(true);
}

void
qsessionframe::slot_macro_pick (const QString & name)
{
    std::string line = name.toStdString();
    size_t pos = line.find_first_of(":");
    m_macro_name = line.substr(0, pos);             /* could be empty       */
}

void
qsessionframe::slot_midi_buss (int b)
{
    m_rpn_buss = b == 0 ? null_buss() : b - 1 ;
}

void
qsessionframe::slot_macro_send ()
{
    QString name = ui->macroComboBox->currentText();
    std::string line = name.toStdString();
    size_t pos = line.find_first_of(":");
    line = line.substr(0, pos);
    if (is_null_buss(m_rpn_buss))
    {
        (void) perf().send_macro(line);             /* use midicontrolout   */
    }
    else
    {
        const midimacro & mac { perf().get_macro(line) };
        (void) perf().send_macro_bytes(mac, m_rpn_buss);
    }
}

void
qsessionframe::slot_macro_delete ()
{
    QString name = ui->macroComboBox->currentText();
    if (! name.isEmpty())
    {
        std::string line = name.toStdString();
        size_t pos = line.find_first_of(":");
        line = line.substr(0, pos);

        midicontrolout & mco { perf().midi_control_out() };
        bool ok = mco.delete_macro(line);
        if (ok)
        {
            perf().notify_macro_change
            (
                m_macro_name, performer::macro::removed
            );
        }
    }
}

void
qsessionframe::session_manager (const std::string & text)
{
    ui->sessionManagerNameText->setText(qt(text));
}

void
qsessionframe::session_path (const std::string & text)
{
    std::string t { shorten_file_spec(text, c_path_length_max) };
    ui->sessionNameText->setText(qt(t));
}

void
qsessionframe::session_display_name (const std::string & text)
{
    ui->displayNameText->setText(qt(text));
}

void
qsessionframe::session_client_id (const std::string & text)
{
    ui->clientIdText->setText(qt(text));
}

void
qsessionframe::session_URL (const std::string & text)
{
    ui->sessionUrlText->setText(qt(text));
}

void
qsessionframe::session_log_file (const std::string & text)
{
    std::string t { shorten_file_spec(text, c_path_length_max) };
    ui->lineEditLogFile->setText(qt(t));
}

void
qsessionframe::slot_log_file ()
{
    QString text = ui->lineEditLogFile->text();
    std::string temp = text.toStdString();
    if (temp != usr().option_logfile())
    {
        usr().option_logfile(temp);     /* sets usr().option_use_logfile()  */
        session_log_file(usr().option_logfile());
        rc().auto_usr_save(true);
        usr().modify();
        enable_reload_button(true);

        /*
         * Unecessary.
         *
         * ui->pushButtonLogFileClear->setEnabled(! temp.empty());
         */
    }
}

void
qsessionframe::slot_log_file_clear()
{
    ui->lineEditLogFile->clear();
    slot_log_file();
}

void
qsessionframe::song_path (const std::string & text)
{
    std::string t { shorten_file_spec(text, c_path_length_max) };
    ui->songPathText->setText(qt(t));
}

void
qsessionframe::last_used_dir (const std::string & text)
{
    std::string t { shorten_file_spec(text, c_path_length_max) };
    ui->lineEditLastUsedDir->setText(qt(t));
}

/*
 *  We must accept() the key-event, otherwise even key-events in the QLineEdit
 *  items are propagated to the parent, where they then get passed to the
 *  performer as if they were keyboards controls (such as a pattern-toggle
 *  hot-key).
 */

void
qsessionframe::keyPressEvent (QKeyEvent * event)
{
    event->accept();
}

void
qsessionframe::keyReleaseEvent (QKeyEvent * event)
{
    event->accept();
}

bool
qsessionframe::on_macro_change
(
    const std::string & /* macroname */,
    performer::macro operation
)
{
    bool result { operation != performer::macro::sent };
    if (result)
    {
        populate_macro_combo();
    }
    return result;
}

}               // namespace seq66

/*
 * qsessionframe.cpp
 *
 * vim: sw=4 ts=4 wm=4 et ft=cpp
 */

