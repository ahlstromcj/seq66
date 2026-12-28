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
 * \file          qsmainwnd.cpp
 *
 *  This module declares/defines the base class for the main window.
 *
 * \library       seq66 application
 * \author        Chris Ahlstrom
 * \date          2018-01-01
 * \updates       2026-12-27
 * \license       GNU GPLv2 or above
 *
 *  The main window is known as the "Patterns window" or "Patterns panel".  It
 *  holds the "Pattern Editor" or "Sequence Editor".  The main window consists
 *  of two object:  mainwnd, which provides the user-interface elements that
 *  surround the patterns, and the live-grid, which implements the behavior of
 *  the pattern slots.
 *
 * Menu Entries for NSM:
 *
 *  New MIDI FIle   new_session()           Clear file/playlist, set new name.
 *  Import [Open]   import_midi_into_session()   Imports only a MIDI file.
 *  Save session    save_session()          Save MIDI and configs in session.
 *  Save As         HIDDEN                  See Export from session.
 *  Export from ... save_file_as()          Copy MIDI file outside of session.
 *  Close (hidden)  quit_session            Detach from session management.
 *
 * Normal Menu Entries:
 *
 *  New             new_file()              Clear file/playlist
 *  Open            select_and_load_file()  Read file from anywhere
 *  Save            save_file()             Save file in original location
 *  Save As         save_file_as()          Save file anywhere, new name
 *  Recent files    open_recent_file()      Get a particular recent file
 *
 * Common Menu Entries:
 *
 *  Export Song     export_song()           Export song merging triggers
 *  Export as MIDI  export_file_as_midi()   Save as regular SMF 1 MIDI file
 *  Export SMF 0    export_file_as_smf_0()  Save as regular SMF 0 MIDI file
 *  Export Config:  export_project ()       Save all configuration files
 *  Import MIDI     import_midi_into_set()  Import MIDI into current set
 *  Import Project  import_project()        Import a project configuration
 *  Quit/Exit       quit()                  Normal Qt application closing
 *  Help            show_qsabout()          Show Help About (version info)
 *                  show_qsbuildinfo()      Show features of the build
 *                  show_qsappinfo()        Show additional features
 *                  show_qslogview()        Show the configured log file.
 */

#undef USE_QDESKTOPSERVICES
#if defined USE_QDESKTOPSERVICES
#include <QDesktopServices>             /* used for opening a URL           */
#else
#include "os/shellexecute.hpp"          /* seq66::open_pdf(), open_url()    */
#endif

#include <iomanip>                      /* std::hex, std::setw()            */
#include <cmath>                        /* std::fabs()                      */
#include <sstream>                      /* std::ostringstream               */
#include <utility>                      /* std::make_pair()                 */

#include "cfg/cmdlineopts.hpp"          /* write_options_files()            */
#include "ctrl/keystroke.hpp"           /* seq66::keystroke class           */
#include "midi/wrkfile.hpp"             /* seq66::wrkfile class             */
#include "play/songsummary.hpp"         /* seq66::write_song_summary()      */
#include "util/strfunctions.hpp"        /* seq66::string_to_int()           */
#include "qlearnframe.hpp"              /* seq66::qlearnframe               */
#include "qliveframeex.hpp"             /* seq66::qliveframeex container    */
#include "qmutemaster.hpp"              /* shows a map of mute-groups       */
#include "qperfeditex.hpp"              /* seq66::qperfeditex container     */
#include "qperfeditframe64.hpp"         /* seq66::qperfeditframe64 class    */
#include "qperfnames.hpp"               /* seq66::qperfnames pointer access */
#include "qperfroll.hpp"                /* seq66::qperfroll pointer access  */
#include "qplaylistframe.hpp"           /* seq66::qplaylistframe class      */
#include "qrpnframe.hpp"                /* seq66::qrpnframe dialog class    */
#include "qsabout.hpp"                  /* seq66::qsabout dialog class      */
#include "qsappinfo.hpp"                /* seq66::qsappinfo dialog class    */
#include "qslogview.hpp"                /* seq66::qslogview dialog class    */
#include "qsbuildinfo.hpp"              /* seq66::qsbuildinfo dialog class  */
#include "qseditoptions.hpp"            /* seq66::qseditoptions dialog      */
#include "qseqeditex.hpp"               /* seq66::qseqeditex container      */
#include "qseqeditframe64.hpp"          /* seq66::qseqeditframe64 class     */
#include "qseqeventframe.hpp"           /* a new event editor for Qt        */
#include "qsessionframe.hpp"            /* shows session information        */
#include "qsetmaster.hpp"               /* shows a map of all sets          */
#include "qsmaintime.hpp"               /* seq66::qsmaintime panel class    */
#include "qsmainwnd.hpp"                /* seq66::qsmainwnd main window     */
#include "qslivegrid.hpp"               /* seq66::qslivegrid panel          */
#include "qt5_helpers.hpp"              /* seq66::qt(), qt_set_icon() etc.  */
#include "qt5nsmanager.hpp"             /* seq66::qt5nsmanager session mgr. */
#include "util/filefunctions.hpp"       /* seq66::file_extension_match()    */

/*
 *  A signal handler is defined in daemonize.cpp, used for quick & dirty
 *  signal handling.  Thanks due to user falkTX!
 */

#include "os/daemonize.hpp"             /* seq66::session_close(), etc.     */
#include "ui_qsmainwnd.h"
#include "pixmaps/learn.xpm"
#include "pixmaps/learn2.xpm"
#include "pixmaps/loop.xpm"
#include "pixmaps/panic.xpm"           /* panic.xpm was too big and fuzzy  */
#include "pixmaps/pause.xpm"
#include "pixmaps/perfedit.xpm"
#include "pixmaps/play2.xpm"
#include "pixmaps/song_rec_no_snap.xpm"
#include "pixmaps/song_rec_off.xpm"
#include "pixmaps/song_rec_on.xpm"      /* #include "pixmaps/song_rec.xpm" */
#include "pixmaps/stop.xpm"
#include "pixmaps/rec_ex_buss.xpm"      /* green    */
#include "pixmaps/rec_ex_channel.xpm"   /* yellow   */
#include "pixmaps/rec_ex_normal.xpm"    /* red      */

#if SEQ66_PORTMIDI_SUPPORT
#include "icons/route66.xpm"
#endif

/**
 *  This is an option, on by default, in libseq66/include/seq66_features.h.
 */

#if defined SEQ66_USE_SHOW_HIDE_BUTTON
#include "pixmaps/hide.xpm"
#include "pixmaps/show.xpm"
#endif

/**
 *  Used in show_error_box_ex().
 */

#define SEQ66_ERROR_BOX_WIDTH       600

namespace seq66
{

/**
 *  The default name of the current (if empty) tune.  Also refer to the
 *  function rc().session_midi_filename().
 */

const std::string s_default_tune = "newtune.midi";

/**
 *  Manifest constant to indicate the location of each main-window tab.
 */

enum tabs_t
{
    Tab_Live        =  0,
    Tab_Song        =  1,
    Tab_Editor      =  2,
    Tab_Events      =  3,
    Tab_Playlist    =  4,
    Tab_Set_Master  =  5,
    Tab_Mute_Master =  6,
    Tab_Session     =  7
};

/**
 *  Manifest constants for the beat-measure and beat-length combo-boxes.
 *
 *  Unused:
 *
 *      static const int s_beat_measure_count   = 16;
 */

/**
 *  Given a display coordinate, looks up the screen and returns its geometry.
 *  If no screen was found, return the primary screen's geometry
 */

static QRect
desktop_rectangle (const QPoint & p)
{
    QList<QScreen *> screens = QGuiApplication::screens();
    Q_FOREACH(const QScreen *screen, screens)
    {
        if (screen->geometry().contains(p))
            return screen->geometry();
    }
    return QGuiApplication::primaryScreen()->geometry();
}

/**
 *  Provides the main window for the application.
 *
 * \param p
 *      Provides the performer object to use for interacting with this
 *      sequence.
 *
 * \param midifilename
 *      Provides an optional MIDI file-name.  If provided, the file is opened
 *      immediately.
 *
 * \param usensm
 *      If true, this changes the menu to be suitable for keeping work
 *      products inside an NSM session directory.
 *
 * \param parent
 *      Provides the parent window/widget for this container window.  Defaults
 *      to null.
 */

qsmainwnd::qsmainwnd
(
    performer & p,
    const std::string & midifilename,
    bool usensm,
    qt5nsmanager * sessionmgr
) :
    QMainWindow             (nullptr),
    performer::callbacks    (p),
    ui                      (new Ui::qsmainwnd),
    m_session_mgr           (sessionmgr),
    m_initial_width         (0),
    m_initial_height        (0),
    m_live_frame            (nullptr),
    m_perfedit              (nullptr),
    m_song_frame64          (nullptr),
    m_edit_frame            (nullptr),
    m_event_frame           (nullptr),
    m_playlist_frame        (nullptr),
    m_msg_error             (nullptr),
    m_msg_save_changes      (nullptr),
    m_timer                 (nullptr),
    m_menu_recent           (nullptr),          /* QMenu *                  */
    m_recent_action_list    (),                 /* QList<QAction *>         */
    m_beat_ind              (nullptr),
    m_dialog_prefs          (nullptr),
    m_dialog_about          (nullptr),
    m_dialog_build_info     (nullptr),
    m_dialog_app_info       (nullptr),
    m_dialog_log_view       (nullptr),
    m_session_frame         (nullptr),
    m_set_master            (nullptr),
    m_mute_master           (nullptr),
#if SEQ66_MIDI_LEARN_SUPPORT
    m_midi_learn_frame      (nullptr),
#endif
    m_rpn_wnd               (nullptr),
    m_ppqn_list             (supported_ppqns(), true),  /* add a blank slot */
    m_beatwidth_list        (beatwidth_items()),        /* settings module  */
    m_beats_per_bar_list    (beats_per_bar_items()),    /* ditto            */
    m_main_bpm              (0.0),
    m_control_status        (automation::ctrlstatus::none),
    m_song_mode             (false),
    m_is_looping            (false),
    m_use_nsm               (usensm),
    m_is_title_dirty        (true),
    m_tick_time_format      (timeformat::ticks),        /* changed in ctor  */
    m_previous_tick         (0),
    m_is_playing_now        (false),
    m_open_editors          (),
    m_open_live_frames      (),
    m_perf_frame_visible    (false),
    m_current_main_set      (0),
    m_shrunken              (usr().shrunken())
{
    ui->setupUi(this);

    /*
     * Does not seem to work.
     */

    setMouseTracking(true);                     /* NEW ca 2025-09-17        */

#if SEQ66_PORTMIDI_SUPPORT

    /*
     * Let's try to use a true Windows icon here to override the Linux-allowed
     * xpm file defined the the qsmainwnd.ui file. That doesn't work, so we
     * fall back to our reliable #include xpm method.
     */

#if defined THIS_CODE_WORKS
    QIcon icon;
    icon.addFile
    (
        QString::fromUtf8(":/icons/route66.ico"),
        QSize(), QIcon::Normal, QIcon::On
    );
    setWindowIcon(icon);
#else
    QPixmap pixmap(route66);
    QIcon icon;
    icon.addPixmap(pixmap, QIcon::Normal, QIcon::On);
    setWindowIcon(icon);
#endif

#endif  // SEQ66_PORTMIDI_SUPPORT

    int w = usr().mainwnd_x();                  /* normal, maybe scaled     */
    int h = usr().mainwnd_y();
    resize(QSize(w, h));                        /* scaled values            */
    w = usr().mainwnd_x_min();                  /* scaled even smaller      */
    h = usr().mainwnd_y_min();
    setMinimumSize(QSize(w, h));                /* minimum values           */

    QPoint pt;                                  /* default at (0, 0)        */
    QRect screen = desktop_rectangle(pt);       /* avoids deprecated func   */
    int x = (screen.width() - width()) / 2;     /* center on the screen     */
    int y = (screen.height() - height()) / 2;
    move(x, y);

    if (usr().lock_main_window())
        setFixedSize(width(), height());

    /*
     *  Combo-box for tweaking the PPQN.
     */

    (void) set_ppqn_combo();

    /*
     * Global output buss items.  Connected later on in this constructor.
     */

    const clockslist & opm = output_port_map();
    mastermidibus * mmb = cb_perf().master_bus();
    ui->cmb_global_bus->addItem("None");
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
                cb_perf().ui_get_clock
                (
                    bussbyte(b), ec, busname, portname::brief
                )
            };
            if (ok)
            {
                ui->cmb_global_bus->addItem(qt(busname));
                if (port_unusable(ec))
                    enable_bus_item(b + 1, false);
            }
        }

        /*
         * Global buss combo-box.  If we set the buss override, we have to add
         * 1 to it to allow for the "None" entry.
         */

        bussbyte buss_override = usr().midi_buss_override();
        if (is_good_buss(buss_override) && buss_override < buses)
            ui->cmb_global_bus->setCurrentIndex(int(buss_override) + 1);
        else
            ui->cmb_global_bus->setCurrentIndex(0);

        connect
        (
            ui->cmb_global_bus, SIGNAL(currentIndexChanged(int)),
            this, SLOT(update_midi_bus(int))
        );
    }

    /*
     * Fill options for beats per measure in the combo box, and set the
     * default.  For both the beat-measure and beat-length combo-boxes, we
     * tack on an additional entry for "32".
     */

    (void) fill_combobox(ui->cmb_beat_measure, beats_per_bar_list());

    /*
     * Fill options for beat length (beat width) in the combo box, and set the
     * default.  Note that the actual value is selected via a switch statement
     * in the update_beat_length() function.  See that function for the true
     * story.
     */

    (void) fill_combobox(ui->cmb_beat_length, beatwidth_list());
    m_msg_save_changes = new QMessageBox(this);
    m_msg_save_changes->setText(tr("Unsaved changes detected."));
    m_msg_save_changes->setInformativeText(tr("Do you want to save them?"));
    m_msg_save_changes->setStandardButtons
    (
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel
    );
    m_msg_save_changes->setDefaultButton(QMessageBox::Save);

    /*
     * B:B:T vs H:M:S button is now incorporated into the tick/time display.
     * Set HMS/BBT text and background color.
     */

    std::string css = usr().time_colors_css();
    if (! css.empty())
        ui->btnBBTHMS->setStyleSheet(qt(css));

    toggle_time_format(true);           /* slightly tricky */
    connect
    (
        ui->btnBBTHMS, SIGNAL(clicked(bool)),
        this, SLOT(toggle_time_format(bool))
    );
    m_dialog_prefs = new (std::nothrow) qseditoptions(cb_perf(), this);

    /*
     *  Main time bar at top right.
     */

    m_beat_ind = new (std::nothrow) qsmaintime
    (
        cb_perf(), ui->verticalWidget /*this*/, 4, 4
    );
    m_dialog_about = new (std::nothrow) qsabout(this);
    m_dialog_app_info = new (std::nothrow) qsappinfo(this);
    m_dialog_log_view = new (std::nothrow) qslogview(this);
    m_dialog_build_info = new (std::nothrow) qsbuildinfo(this);
    make_perf_frame_in_tab();           /* create m_song_frame64 pointer    */
    m_live_frame = new (std::nothrow) qslivegrid
    (
        cb_perf(), this, screenset::unassigned(), ui->LiveTab
    );
    if (not_nullptr(m_live_frame))
    {
        ui->LiveTabLayout->addWidget(m_live_frame);
    }
    m_playlist_frame = new (std::nothrow) qplaylistframe
    (
        cb_perf(), this, ui->PlaylistTab
    );
    if (not_nullptr(m_playlist_frame))
        ui->PlaylistTabLayout->addWidget(m_playlist_frame);

    connect
    (
        ui->actionExportProject, SIGNAL(triggered(bool)),
        this, SLOT(export_project())
    );
    connect
    (
        ui->actionExportSong, SIGNAL(triggered(bool)),
        this, SLOT(export_song())
    );
    connect
    (
        ui->actionExportMIDI, SIGNAL(triggered(bool)),
        this, SLOT(export_file_as_midi())
    );
    connect
    (
        ui->actionExportSMF0, SIGNAL(triggered(bool)),
        this, SLOT(export_file_as_smf_0())
    );
    if (cb_perf().smf_format() != 0)
        ui->smf0Button->hide();
    else
        ui->smf0Button->show();

    /*
     * File / Import / Import MIDI to Current Set. This action reads a MIDI
     * file and inserts it into the currently-selected set.
     */

    connect
    (
        ui->actionImportMIDI, SIGNAL(triggered(bool)),
        this, SLOT(import_midi_into_set())
    );

    /**
     * File / Import / Import Project.
     */

    connect
    (
        ui->actionImportProject, SIGNAL(triggered(bool)),
        this, SLOT(import_project())
    );

    /**
     * File / Import / Import Playlist. This action will import a playlsit
     * and all of the tunes associated with it.
     */

    connect
    (
        ui->actionImportPlaylist, SIGNAL(triggered(bool)),
        this, SLOT(import_playlist())
    );

    if (use_nsm())
    {
        /*
         * Xfce4 doesn't seem to respect this flag change!
         */

        Qt::WindowFlags f = windowFlags();
        Qt::WindowFlags c = Qt::WindowCloseButtonHint;
        f = f & (~c);
        setWindowFlags(f);
        connect_nsm_slots();
    }
    else
        connect_normal_slots();

    connect(ui->actionQuit, SIGNAL(triggered(bool)), this, SLOT(quit()));

    /*
     * Help menu.
     */

    connect
    (
        ui->actionAbout, SIGNAL(triggered(bool)),
        this, SLOT(show_qsabout())
    );
    connect
    (
        ui->actionBuildInfo, SIGNAL(triggered(bool)),
        this, SLOT(show_qsbuildinfo())
    );
    connect
    (
        ui->actionAppInfo, SIGNAL(triggered(bool)),
        this, SLOT(show_qsappinfo())
    );
    connect
    (
        ui->actionLogView, SIGNAL(triggered(bool)),
        this, SLOT(show_qslogview())
    );
    connect
    (
        ui->actionSongSummary, SIGNAL(triggered(bool)),
        this, SLOT(slot_summary_save())
    );
    connect
    (
        ui->actionTutorial, SIGNAL(triggered(bool)),
        this, SLOT(slot_tutorial())
    );
    connect
    (
        ui->actionUserManual, SIGNAL(triggered(bool)),
        this, SLOT(slot_user_manual())
    );

#if SEQ66_MIDI_LEARN_SUPPORT
#if defined USE_OLD_LAYOUT
    connect
    (
        ui->actionMIDILearn, SIGNAL(triggered(bool)),
        this, SLOT(slot_midi_learn_help())
    );
#else
    connect
    (
        ui->action_Quick_Reference, SIGNAL(triggered(bool)),
        this, SLOT(slot_midi_learn_help())
    );
    connect
    (
        ui->action_Tutorial, SIGNAL(triggered(bool)),
        this, SLOT(slot_midi_learn_tutorial())
    );
    connect
    (
        ui->action_Cheat_sheet, SIGNAL(triggered(bool)),
        this, SLOT(slot_midi_learn_cheat_sheet())
    );
#endif
#else
    ui->actionMIDILearn->setVisible(false);
#endif

    /*
     * Edit Menu.  First connect the preferences dialog to the main window's
     * Edit / Preferences menu entry.  Then connect all the new Edit menu
     * entries. We wire in a slot to allow syncing the Preferences dialog
     * with the current status.
     */

    if (not_nullptr(m_dialog_prefs))
    {
        connect
        (
            ui->actionPreferences, SIGNAL(triggered(bool)),
            this, SLOT(slot_open_edit_prefs())
        );
    }
    connect
    (
        ui->actionSongEditor, SIGNAL(triggered(bool)),
        this, SLOT(open_performance_edit())
    );
    connect
    (
        ui->actionSongTranspose, SIGNAL(triggered(bool)),
        this, SLOT(apply_song_transpose())
    );
    connect
    (
        ui->actionClearMuteGroups, SIGNAL(triggered(bool)),
        this, SLOT(clear_mute_groups())
    );
    connect
    (
        ui->actionReloadMuteGroups, SIGNAL(triggered(bool)),
        this, SLOT(reload_mute_groups())
    );
    connect
    (
        ui->actionMuteAllTracks, SIGNAL(triggered(bool)),
        this, SLOT(set_song_mute_on())
    );
    connect
    (
        ui->actionUnmuteAllTracks, SIGNAL(triggered(bool)),
        this, SLOT(set_song_mute_off())
    );

    /*
     * Provide a menu entry to toggle all tracks.  We also add a track toggle
     * button for quicker access.
     */

    connect
    (
        ui->actionToggleAllTracks, SIGNAL(triggered(bool)),
        this, SLOT(set_song_mute_toggle())
    );

    connect
    (
        ui->actionMacros, SIGNAL(triggered(bool)),
        this, SLOT(set_macros())
    );

    std::string keyname
    {
        cb_perf().automation_key(automation::slot::toggle_mutes)
    };
    tooltip_with_keystroke(ui->btnMute, keyname);
    ui->btnMute->setCheckable(true);                /* ok? */

    /*
     * Keep it enabled even in Song mode.
     *
     * if (cb_perf().song_mode())
     *     ui->btnMute->setEnabled(false);
     */

    connect
    (
        ui->btnMute, SIGNAL(clicked(bool)),
        this, SLOT(set_song_mute_toggle())
    );
    connect
    (
        ui->actionCopyCurrentSet, SIGNAL(triggered(bool)),
        this, SLOT(set_playscreen_copy())
    );
    ui->actionCopyCurrentSet->setEnabled(true);
    connect
    (
        ui->actionPasteToCurrentSet, SIGNAL(triggered(bool)),
        this, SLOT(set_playscreen_paste())
    );
    ui->actionPasteToCurrentSet->setEnabled(false);

    /*
     * Stop button.
     */

    ui->btnStop->setCheckable(true);
    keyname = cb_perf().automation_key(automation::slot::stop);
    tooltip_with_keystroke(ui->btnStop, keyname);
    connect(ui->btnStop, SIGNAL(clicked(bool)), this, SLOT(stop_playing()));
    qt_set_icon(stop_xpm, ui->btnStop);

    /*
     * Pause button.
     */

    ui->btnPause->setCheckable(true);
    keyname = cb_perf().automation_key(automation::slot::playback);
    tooltip_with_keystroke(ui->btnPause, keyname);
    connect(ui->btnPause, SIGNAL(clicked(bool)), this, SLOT(pause_playing()));
    qt_set_icon(pause_xpm, ui->btnPause);

    /*
     * Play button. Adding support bit by bit for showing the automation key
     * in the tool-tips where applicable. Per issue #114.
     */

    ui->btnPlay->setCheckable(true);
    keyname = cb_perf().automation_key(automation::slot::start);
    tooltip_with_keystroke(ui->btnPlay, keyname);
    connect(ui->btnPlay, SIGNAL(clicked(bool)), this, SLOT(start_playing()));
    qt_set_icon(play2_xpm, ui->btnPlay);
    ui->btnPlay->setFocus();

    /*
     * L/R Loop button (and Text Underrun button hiding). While working issue
     * #114, added automation::slot::loop_LR to the mix.
     */

    if (m_shrunken)
    {
        ui->btnLoop->hide();
        ui->txtUnderrun->hide();
        ui->lineEditPpqn->hide();
        status_message("GUI is 'shrunken'");
    }
    else
    {
        ui->btnLoop->setCheckable(true);
        ui->btnLoop->setChecked(cb_perf().looping());
        keyname = cb_perf().automation_key(automation::slot::loop_LR);
        tooltip_with_keystroke(ui->btnLoop, keyname);
        connect(ui->btnLoop, SIGNAL(clicked(bool)), this, SLOT(set_loop(bool)));
        qt_set_icon(loop_xpm, ui->btnLoop);
    }

    /*
     * Song Play (Live vs Song) button.
     */

    ui->btnSongPlay->setCheckable(false);   /* hmmmmmm */
    keyname = cb_perf().automation_key(automation::slot::song_mode);
    tooltip_with_keystroke(ui->btnSongPlay, keyname);
    connect
    (
        ui->btnSongPlay, SIGNAL(clicked(bool)),
        this, SLOT(set_song_mode(bool))
    );

    /*
     * New Record button to select the current pattern for recording,
     * all input-bussed patterns, or all patterns that have an output channel
     * in force.
     */

    connect
    (
        ui->btnRecordEx, SIGNAL(clicked(bool)),
        this, SLOT(recording_ex(bool))
    );
    update_record_by_status();

    /*
     * Record-Song button. What about the song_rec_off_xpm file?
     */

    keyname = cb_perf().automation_key(automation::slot::song_record);
    tooltip_with_keystroke(ui->btnRecord, keyname);
    connect
    (
        ui->btnRecord, SIGNAL(clicked(bool)),
        this, SLOT(song_recording(bool))
    );
    qt_set_icon(song_rec_off_xpm, ui->btnRecord);

    /*
     * Performance Editor button. The keystroke shortcut specified in the
     * ui file.
     */

    if (m_shrunken)
    {
        ui->btnPerfEdit->hide();
    }
    else
    {
        connect
        (
            ui->btnPerfEdit, SIGNAL(clicked(bool)),
            this, SLOT(load_qperfedit(bool))
        );
        qt_set_icon(perfedit_xpm, ui->btnPerfEdit);
    }

    /*
     * Set-Reset button.
     */

    connect
    (
        ui->setResetButton, SIGNAL(clicked(bool)),
        this, SLOT(reset_sets())
    );

    /*
     * Group-learn ("L") button.
     */

    keyname = cb_perf().automation_key(automation::slot::mod_glearn);
    tooltip_with_keystroke(ui->button_learn, keyname);
    connect
    (
        ui->button_learn, SIGNAL(clicked(bool)),
        this, SLOT(learn_toggle())
    );
    qt_set_icon(learn_xpm, ui->button_learn);

    /*
     * Tap BPM button.
     */

    keyname = cb_perf().automation_key(automation::slot::tap_bpm);
    tooltip_with_keystroke(ui->button_tap_bpm, keyname);
    connect
    (
        ui->button_tap_bpm, SIGNAL(clicked(bool)),
        this, SLOT(tap())
    );

    /*
     * Keep Queue button.
     */

    keyname = cb_perf().automation_key(automation::slot::keep_queue);
    tooltip_with_keystroke(ui->button_keep_queue, keyname);
    connect
    (
        ui->button_keep_queue, SIGNAL(clicked(bool)),
        this, SLOT(queue_it())
    );
    ui->button_keep_queue->setCheckable(true);

    /*
     * BPM (beats-per-minute) spin-box.
     */

    std::string keysnames = cb_perf().automation_key(automation::slot::bpm_dn);
    keysnames += " ";
    keysnames += cb_perf().automation_key(automation::slot::bpm_up);
    tooltip_with_keystroke(ui->spinBpm, keysnames);
    m_main_bpm = cb_perf().bpm();
    ui->spinBpm->setReadOnly(false);
    ui->spinBpm->setDecimals(usr().bpm_precision());
    ui->spinBpm->setSingleStep(usr().bpm_step_increment());
    ui->spinBpm->setValue(m_main_bpm);
    connect
    (
        ui->spinBpm, SIGNAL(valueChanged(double)),
        this, SLOT(update_bpm(double))
    );
    connect
    (
        ui->spinBpm, SIGNAL(editingFinished()),
        this, SLOT(edit_bpm())
    );

    /*
     * Beat Length (Width) combo-box.
     */

    connect
    (
        ui->cmb_beat_length, SIGNAL(currentIndexChanged(int)),
        this, SLOT(update_beat_length(int))
    );

    /*
     * Beats-Per-Measure combo-box.
     */

    connect
    (
        ui->cmb_beat_measure, SIGNAL(currentIndexChanged(int)),
        this, SLOT(update_beats_per_measure(int))
    );

    /*
     * Tab-change callback.
     */

    connect
    (
        ui->tabWidget, SIGNAL(currentChanged(int)),
        this, SLOT(tabWidgetClicked(int))
    );

    /*
     * Pattern editor callbacks.  One for editing in the tab, and the other
     * for editing in an external pattern editor window.  Also added is a
     * signal/callback to create an external live-frame window.
     */

    if (not_nullptr(m_live_frame))
    {
        connect_editor_slots();
        connect
        (
            m_live_frame, SIGNAL(signal_live_frame(int)),
            this, SLOT(load_live_frame(int))
        );
    }

    /*
     * Panic button.
     */

    keyname = cb_perf().automation_key(automation::slot::panic);
    tooltip_with_keystroke(ui->btnPanic, keyname);
    connect(ui->btnPanic, SIGNAL(clicked(bool)), this, SLOT(panic()));
    qt_set_icon(panic_xpm, ui->btnPanic);

    /*
     * Set Number and Name.
     */

    QString bname = qt(cb_perf().set_name(0));
    ui->txtBankName->setText(bname);
    ui->spinBank->setRange(0, cb_perf().screenset_max() - 1);
    keysnames = cb_perf().automation_key(automation::slot::ss_dn);
    keysnames += " ";
    keysnames += cb_perf().automation_key(automation::slot::ss_up);
    tooltip_with_keystroke(ui->spinBank, keysnames);
    connect
    (
        ui->setHomeButton, SIGNAL(clicked(bool)),
        this, SLOT(slot_set_home())                 /* "Set 0" button   */
    );
    connect
    (
        ui->spinBank, SIGNAL(valueChanged(int)),
        this, SLOT(update_bank(int))
    );
    connect
    (
        ui->txtBankName, SIGNAL(editingFinished()),
        this, SLOT(update_bank_text())
    );
    connect
    (
        this, SIGNAL(signal_set_change(int)),
        this, SLOT(update_set_change(int))
    );
    connect
    (
        this, SIGNAL(signal_song_action(int)),
        this, SLOT(update_song_action(int))
    );

    /*
     * Mute-group name.
     */

    ui->txtMuteName->setText("None");

    /*
     *  The MIDI file is now opened and read in the performer before the
     *  creation of this window, to avoid issues with unset PPQN values
     *  causing segfaults.
     *
     *      open_file(midifilename);
     */

    update_window_title();
    if (! midifilename.empty())
        enable_save(false);

    load_set_master();
    load_mute_master();
    load_session_frame();
    ui->tabWidget->setCurrentIndex(Tab_Live);
    ui->tabWidget->setTabEnabled(Tab_Events, false);    /* prevents issues  */

    connect
    (
        ui->btnSeq66, SIGNAL(clicked(bool)),
        this, SLOT(slot_close_externals())
    );

#if defined SEQ66_USE_SHOW_HIDE_BUTTON

    /*
     * Show/Hide button.
     */

    ui->btnShowHide->setCheckable(true);
    ui->btnShowHide->setChecked(false);                 /* start w/showing  */
    ui->btnShowHide->setEnabled(true);
    ui->btnShowHide->setToolTip("Show/hide many controls to save space");
    qt_set_icon(hide_xpm, ui->btnShowHide);
    connect
    (
        ui->btnShowHide, SIGNAL(clicked(bool)),
        this, SLOT(slot_show_hide())
    );

#else
    ui->btnShowHide->hide();
#endif

    /*
     * Test button.  This button supports whatever debugging we need to do at
     * any particular time.
     */

    if (rc().investigate_disabled())
    {
        ui->testButton->setToolTip("No Test functionality at present.");
        connect(ui->testButton, SIGNAL(clicked(bool)), this, SLOT(slot_test()));
    }
    else
    {
        if (m_shrunken)
        {
            ui->testButton->hide();
        }
        else
        {
            ui->testButton->setEnabled(false);
            ui->testButton->setToolTip("Developer test button disabled.");
        }
    }
    if (use_nsm())
    {
        std::string tune_name = s_default_tune;
        std::string fname = rc().midi_filename();
        if (! fname.empty())
            tune_name = fname;

        rc().session_midi_filename(tune_name);
    }

#if SEQ66_PORTMIDI_SUPPORT
    ui->alsaJackButton->setText("PortMidi");
    ui->jackTransportButton->hide();
#else
    QString midiengine = rc().with_jack_midi() ? "JACK" : "?" ;
    if (rc().with_alsa_midi())
        midiengine = "ALSA";

    if (usr().in_nsm_session())
        midiengine += " [NSM]";

    if (cb_perf().is_jack_master())
        ui->jackTransportButton->setText("Master");
    else if (cb_perf().is_jack_slave())
        ui->jackTransportButton->setText("Slave");
    else
        ui->jackTransportButton->hide();

    ui->alsaJackButton->setText(midiengine);
#endif

    if (! rc().investigate())
        ui->label_test->hide();

#if SEQ66_MIDI_LEARN_SUPPORT

    /*
     * CONNECT the menu actions to show_midi_learn_frame
     *
     * TODO:
     *
     *      #if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
     */

    connect
    (
        ui->actionLearnLoops, &QAction::triggered, this,
        [=] ()
        {
            show_midi_learn_frame(automation::category::loop);
        }
    );
    connect
    (
        ui->actionLearnMutes, &QAction::triggered, this,
        [=] ()
        {
            show_midi_learn_frame(automation::category::mute_group);
        }
    );

    connect
    (
        ui->actionLearnAutomation, &QAction::triggered, this,
        [=] ()
        {
            show_midi_learn_frame(automation::category::automation);
        }
    );

    /*
     * This is the same function as the "L" button.
     */

    connect
    (
        ui->actionMute_Learn, &QAction::triggered, this,
        [=] ()
        {
            learn_toggle();
        }
    );

#else

    ui->menuLearn->menuAction()->setVisible(false);

#endif          // SEQ66_MIDI_LEARN_SUPPORT

    show();
    show_song_mode(m_song_mode);
    (void) refresh_captions();
    cb_perf().enregister(this);
    m_timer = qt_timer(this, "qsmainwnd", 3, SLOT(conditional_update()));
}

/**
 *  Destroys the user interface and removes any external qperfeditex that
 *  exists.
 */

qsmainwnd::~qsmainwnd ()
{
    /*
     * This should be done by Qt since the "this" parameter was used.
     *
     *  if (not_nullptr(m_msg_error))
     *      delete m_msg_error;
     *
     *  if (not_nullptr(m_msg_save_changes))
     *      delete m_msg_save_changes;
     */

    if (not_nullptr(m_timer))
        m_timer->stop();

    cb_perf().unregister(this);
    delete ui;
}

void
qsmainwnd::lock_main_window (bool lockit)
{
    if (lockit)
        setFixedSize(width(), height());
    else
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
}

void
qsmainwnd::enable_bus_item (int b, bool active)
{
    int index = b;
    enable_combobox_item(ui->cmb_global_bus, index, active);
}

/**
 *  Handles closing this window by calling check(), and, if it returns false,
 *  ignoring the close event.
 *
 *  If running under NSM, we need to respect a SIGTERM signal.  This can come
 *  from the window manager or from nsmd.  To reduce (but not eliminate) the
 *  chance of the user killing the application, we have hidden/disabled the "X"
 *  button and the File / Exit menu entry. Note that sending a SIGTERM must
 *  still work to support NSM, and note that a window manager will likely have
 *  other ways to send a SIGTERM.  See issue #41.
 *
 * \param event
 *      Provides a pointer to the close event to be checked.
 */

void
qsmainwnd::closeEvent (QCloseEvent * event)
{
    /*
     * ca 2026-04-23 Let's stop the timer first.
     */

    if (not_nullptr(m_timer))
        m_timer->stop();

#if SEQ66_MIDI_LEARN_SUPPORT
    if (not_nullptr(m_midi_learn_frame))
        m_midi_learn_frame->close();        /* just signal to close         */
#endif

    if (not_nullptr(m_rpn_wnd))
        delete m_rpn_wnd;

    if (usr().in_nsm_session())
    {
        session_message("Close event with NSM");
        remove_everything();
    }
    else
    {
        session_message("Close event");
        if (check())
            remove_everything();
        else
            event->ignore();
    }
}

/**
 *  Pulls defaults from song frame.
 */

void
qsmainwnd::make_perf_frame_in_tab ()
{
    m_song_frame64 = new (std::nothrow) qperfeditframe64
    (
        cb_perf(), ui->SongTab
    );
    if (not_nullptr(m_song_frame64))
    {
        int bpmeasure = m_song_frame64->get_beats_per_measure();
        int beatwidth = m_song_frame64->get_beat_width();
        ui->SongTabLayout->addWidget(m_song_frame64);
        ui->cmb_beat_length->setCurrentText(QString::number(beatwidth));
        ui->cmb_beat_measure->setCurrentText(QString::number(bpmeasure));
        if (not_nullptr(m_beat_ind))
        {
            ui->layout_beat_ind->addWidget(m_beat_ind);
            m_beat_ind->beat_width(beatwidth);
            m_beat_ind->beats_per_measure(bpmeasure);
        }

        qperfroll * pr = m_song_frame64->perf_roll();
        if (not_nullptr(pr))
        {
            /*
             * This does not make sense; there is no bool
             * parameter in signal_call_editor_ex().
             */

            connect         // standalone sequence editor
            (
                pr, SIGNAL(signal_call_editor_ex(int, bool)),
                this, SLOT(load_qseqedit_ex(int, bool))
            );
        }

        qperfnames * pn = m_song_frame64->perf_names();
        if (not_nullptr(pn))
        {
            connect         // standalone sequence editor
            (
                pn, SIGNAL(signal_call_editor_ex(int, bool)),
                this, SLOT(load_qseqedit_ex(int, bool))
            );
        }
    }
}

/**
 *  Helper to keep buttons in sync.
 */

void
qsmainwnd::stop (bool rewind)
{
    if (rewind)
        cb_perf().auto_stop(true);                          /* rewind to 0  */
    else
        cb_perf().auto_stop();

    ui->btnPause->setChecked(false);    /* force off */
    ui->btnPlay->setChecked(false);     /* force off */
}

/**
 *  Calls performer::stop_key() and unchecks the Play button.
 */

void
qsmainwnd::stop_playing ()
{
    Qt::KeyboardModifiers qkm = QGuiApplication::keyboardModifiers();
    bool rewind = (qkm & Qt::ShiftModifier) != 0;
    cb_perf().last_automation_slot(automation::slot::stop);
    stop(rewind);
    ui->btnPlay->setFocus();
}

/**
 *  Implements the pause button. Using stop() breaks the pause function.
 */

void
qsmainwnd::pause_playing ()
{
    cb_perf().auto_pause();             /* update_play_status() */
    cb_perf().last_automation_slot(automation::slot::playback);
}

/**
 *  Implements the play button.
 */

void
qsmainwnd::start_playing ()
{
    cb_perf().last_automation_slot(automation::slot::start);
    cb_perf().auto_play();
    ui->btnPause->setChecked(false);    /* force off */
    ui->btnStop->setChecked(false);     /* force off */
    ui->btnStop->setFocus();
}

/**
 *  This function handles the status of the Stop, Pause, and Play buttons.
 *  It is needed especially when the user uses the Space bar, Period, or
 *  Escape to change the playing status.
 */

void
qsmainwnd::update_play_status ()
{
    bool in_play = cb_perf().is_pattern_playing();
    bool in_pause = cb_perf().is_pattern_paused();
    bool playstate_change = in_play != m_is_playing_now;
    if (playstate_change)
    {
        m_is_playing_now = in_play;
        if (in_play)
        {
            ui->btnStop->setChecked(false);
            ui->btnPause->setChecked(false);
            ui->btnPlay->setChecked(true);
        }
        else if (in_pause)                      /* as opposed to stopped    */
        {
            ui->btnStop->setChecked(false);
            ui->btnPause->setChecked(true);
            ui->btnPlay->setChecked(false);
        }
        else
        {
            ui->btnStop->setChecked(true);
            ui->btnPause->setChecked(false);
            ui->btnPlay->setChecked(false);
        }
    }
}

void
qsmainwnd::update_record_by_status ()
{
    if (cb_perf().record_by_buss())
    {
        qt_set_icon(rec_ex_buss_xpm, ui->btnRecordEx);      /* green    */
        ui->btnRecordEx->setEnabled(true);
    }
    else if (cb_perf().record_by_channel())
    {
        qt_set_icon(rec_ex_channel_xpm, ui->btnRecordEx);   /* yellow   */
        ui->btnRecordEx->setEnabled(true);
    }
    else
    {
        qt_set_icon(rec_ex_normal_xpm, ui->btnRecordEx);    /* red      */
        ui->btnRecordEx->setEnabled(cb_perf().have_current_seq());
    }
}

/**
 *  There is a button with the same functionality in the Song editor.
 *
 *  The "false" parameter in last_automation_slot() stops a notify
 *  loop leading to a segfault.
 */

void
qsmainwnd::set_loop (bool looping)
{
    cb_perf().looping(looping);
    cb_perf().last_automation_slot(automation::slot::loop_LR, false);
    if (not_nullptr(m_perfedit))
    {
        m_perfedit->set_loop_button(looping);
    }
}

void
qsmainwnd::toggle_loop ()
{
    bool looping = ! cb_perf().looping();
    set_loop(looping);
    cb_perf().last_automation_slot(automation::slot::loop_LR, false);
}

/**
 *  New, depends on mode of recording.  If neither route-by-buss or
 *  route-by-channel is enabled, then the recording status of the performer's
 *  current sequence (if any) is toggled.
 */

void
qsmainwnd::recording_ex (bool record)
{
    bool ok = cb_perf().set_recording_ex(record);
    if (! ok)
    {
        // todo?
    }
}

/**
 *  Note the usage of the Ctrl and Shift keys, when clicking, in relation to
 *  issue #44.
 *
 *      -   No modifier key. Turn snap on for recording.
 *      -   Control key. Turn snap off for recording.
 *      -   Shift. Arm the patterns as soon as play starts.
 */

void
qsmainwnd::song_recording (bool record)
{
    bool dosnap = true;
    bool atstart = false;
    const char ** pixmap = song_rec_on_xpm;
    if (record)
    {
        Qt::KeyboardModifiers qkm = QGuiApplication::keyboardModifiers();
        if (qkm & Qt::ControlModifier)
        {
            dosnap = false;
            pixmap = song_rec_no_snap_xpm;
        }
        if (qkm & Qt::ShiftModifier)
            atstart = true;
    }
    else
    {
        pixmap = song_rec_off_xpm;
    }
    qt_set_icon(pixmap , ui->btnRecord);
    cb_perf().song_record_snap(dosnap);
    cb_perf().song_recording(record, atstart);
    cb_perf().last_automation_slot(automation::slot::song_record);
}

void
qsmainwnd::show_song_mode (bool songmode)
{
    if (songmode)
    {
        ui->btnRecord->setEnabled(true);
        ui->btnSongPlay->setText("Song");
    }
    else
    {
        ui->btnRecord->setChecked(false);
        ui->btnRecord->setEnabled(false);
        ui->btnSongPlay->setText("Live");
    }
}

/**
 *  Sets the song mode, which is actually the JACK start mode.  If true, we
 *  are in playback/song mode.  If false, we are in live mode.
 *
 *  Removed: song_recording(false)
 */

void
qsmainwnd::set_song_mode (bool /*songmode*/)
{
    bool playmode = cb_perf().toggle_song_mode();
    if (playmode)
    {
        /*
         * No longer disabled in Song mode: ui->btnMute->setEnabled(true);
         */
    }
    else
    {
        /*
         * Always enabled now. ui->btnMute->setEnabled(true);
         */

        song_recording(false);
    }
    show_song_mode(playmode);

    /*
     * Disabled. See the comments in qslivegrid.
     *
     *  if (not_nullptr(m_live_frame))
     *      m_live_frame->enable_solo(! playmode);
     */

    cb_perf().last_automation_slot(automation::slot::song_mode, false);
}

void
qsmainwnd::set_ppqn_text (const std::string & text)
{
    if (! text.empty())
    {
        QString p = qt(text);
        ui->lineEditPpqn->setText(p);
    }
}

void
qsmainwnd::set_ppqn_text (int ppq)
{
    if (ppqn_in_range(ppq))
    {
        std::string temp = std::to_string(ppq);
        QString ppqntext = qt(temp);
        ui->cmb_ppqn->setItemText(0, ppqntext);
        usr().file_ppqn(ppq);
        ui->cmb_ppqn->setCurrentIndex(0);
    }
}

/**
 *  Also restores the BPM (tempo) value.
 */

void
qsmainwnd::reset_ppqn ()
{
    usr().reset_ppqn();                 /* restore startup PPQN */
    cb_perf().ppqn(usr().midi_ppqn());

    std::string pstring = std::to_string(usr().midi_ppqn());
    set_ppqn_text(pstring);

    int index = ppqn_list().index(pstring) - 1;
    ui->cmb_ppqn->setCurrentIndex(index);
    update_bpm(usr().midi_beats_per_minute());
}

bool
qsmainwnd::set_ppqn_combo ()
{
    int ppq = cb_perf().ppqn();
    std::string p = std::to_string(ppq);
    bool result = fill_combobox(ui->cmb_ppqn, ppqn_list(), p);
    if (result)
    {
        std::string pstring = std::to_string(ppq);
        ui->lineEditPpqn->setReadOnly(true);
        set_ppqn_text(pstring);
        connect
        (
            ui->cmb_ppqn, SIGNAL(currentTextChanged(const QString &)),
            this, SLOT(update_ppqn_by_text(const QString &))
        );
    }
    return result;
}

/**
 *  This gets called when just typing numbers into the BPM field! It gets
 *  called before edit_bpm().
 *
 *  This doesn't make sense, isn't the BPM value definitely different???
 */

void
qsmainwnd::update_bpm (double bp)
{
    /*
     * midibpm bpold = m_main_bpm;
     * ui->spinBpm->value() already changed!
     */

    midibpm bpold = cb_perf().get_beats_per_minute();
    if (bp != bpold)
    {
        automation::slot s
        {
            bp > bpold ?
                automation::slot::bpm_up :
                automation::slot::bpm_dn
        };
        if (std::fabs(bp - bpold) > 1.5)                /* was Ctrl active? */
        {
            s = bp > bpold ?
                automation::slot::bpm_page_up :
                automation::slot::bpm_page_dn ;
        }
        if (cb_perf().set_beats_per_minute(midibpm(bp), true))
        {
            m_main_bpm = bp;
            enable_save();
        }
        cb_perf().last_automation_slot(s);
    }
}

void
qsmainwnd::edit_bpm ()
{
    midibpm bp = ui->spinBpm->value();
    if (cb_perf().set_beats_per_minute(bp, true))
        enable_save();
}

void
qsmainwnd::slot_open_edit_prefs ()
{
    if (not_nullptr(m_dialog_prefs))
    {
        m_dialog_prefs->show();
        m_dialog_prefs->sync();
    }
}

void
qsmainwnd::hide_edit_prefs ()
{
    if (not_nullptr(m_dialog_prefs))
        m_dialog_prefs->hide();
}

void
qsmainwnd::slot_summary_save ()
{
    std::string fname = rc().midi_filename();       /* a full pathspec  */
    if (fname.empty())
    {
        // nothing to do yet
    }
    else
    {
        fname = file_extension_set(fname, ".text");
        if (show_text_file_dialog(this, fname))
            write_song_summary(cb_perf(), fname);
    }
}

void
qsmainwnd::slot_tutorial ()
{
#if defined USE_QDESKTOPSERVICES            /* currently undefined      */
    QString link = qt(tutpath);             /* "http://www.google.com"  */
    QDesktopServices::openUrl(QUrl(link));
#else
    (void) open_tutorial();
#endif
}

/**
 *  To do: tighten this up a bit.
 */

void
qsmainwnd::slot_user_manual ()
{
#if defined USE_QDESKTOPSERVICES            /* currently undefined      */
    QString link = qt(docpath);
    QDesktopServices::openUrl(QUrl::fromLocalFile(link));
#else
    (void) open_user_manual();
#endif
}

/**
 *  From qsappinfo:
 *
 *      open_html("midi_learn", "Seq66 MIDI Learn");
 */

void
qsmainwnd::slot_midi_learn_help ()
{
#if SEQ66_MIDI_LEARN_SUPPORT

    static const std::string s_error_html
    {
        "<html>"
        "<head>"
        "<meta name=\"qrichtext\" content=\"1\" />"
        "<meta charset=\"utf-8\" />"
        "</head>"
        "<body><i>Could not find the MIDI Learn file</i></body>"
        "</html>"
    };
    QDialog * dialog = new (std::nothrow) QDialog(this);
    if (not_nullptr(dialog))
    {
        QTextBrowser * browser = new (std::nothrow) QTextBrowser();
        if (not_nullptr(browser))
        {
            dialog->setWindowTitle("MIDI Learn");
            dialog->resize(640, 540);

            std::string html = open_share_doc_file("midi_learn.html");
            if (html.empty())
            {
                html = s_error_html;
            }
            browser->setLineWrapMode(QTextEdit::WidgetWidth);
            browser->setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
            browser->setHtml(qt(html));

            QVBoxLayout * layout = new (std::nothrow) QVBoxLayout(dialog);
            if (not_nullptr(layout))
            {
                layout->addWidget(browser);
                dialog->setLayout(layout);
                dialog->exec();                     /* opens in modal mode  */
            }
            delete browser;
        }
        delete dialog;
    }
#endif
}

void
qsmainwnd::slot_midi_learn_tutorial ()
{
#if SEQ66_MIDI_LEARN_SUPPORT
    (void) open_midi_learn_tutorial();
#endif
}

void
qsmainwnd::slot_midi_learn_cheat_sheet ()
{
#if SEQ66_MIDI_LEARN_SUPPORT
    (void) open_midi_learn_cheat_sheet();
#endif
}


/**
 *  For NSM usage, this function replaces the "Open" operation.  It will
 *  create a copy of the file which is then saved at the session path provided
 *  by NSM.  The question is, do we want to import configuration files as well
 *  as a MIDI file?  Well, no, because, when we first run qseq66 via NSM, we
 *  immediately create the $NSM_HOME/config directory and immediately copy the
 *  configuration files from $HOME/.config/seq66 there.
 *
 *  So here, we want to ask the user for the MIDI/WRK file, read it in, and
 *  then immediately save it to the $NSM_HOME/midi directory.
 */

void
qsmainwnd::import_midi_into_session ()
{
    if (use_nsm())
    {
        std::string selectedfile;
        (void) load_into_session(selectedfile);
    }
}

bool
qsmainwnd::load_into_session (const std::string & selectedfile)
{
    bool result = false;
    std::string filename = selectedfile;
    if (show_open_file_dialog(filename))
    {
        if (open_file(filename))
        {
            /*
             * Change the filename to reflect the base NSM directory
             * and immediately save it.
             */

            std::string basename = filename_base(filename);
            rc().session_midi_filename(basename);       /* make NSM name    */

            std::string mfilename = rc().midi_filename();
            song_path(mfilename);
            last_used_dir(rc().last_used_dir());        /* hope this is set */

            std::string msg = save_file(mfilename, false) ?
                "Saved: " : "Failed to save: ";

            msg += rc().midi_filename();
            show_error_box(msg);
            result = true;
            if (not_nullptr(m_mute_master))
                m_mute_master->group_needs_update();
        }
        else
        {
            /* open_file() will show the error message. */
        }
    }
    return result;
}

/**
 *  Shows the "Open" file dialog.  If a file is selected, then the file is
 *  opened.
 */

void
qsmainwnd::select_and_load_file ()
{
    std::string selectedfile = rc().last_used_dir();
    if (show_open_file_dialog(selectedfile))
    {
        if (open_file(selectedfile))
        {
            if (! usr().is_buss_override())
                ui->cmb_global_bus->setCurrentIndex(0);

            if (not_nullptr(m_mute_master))
                m_mute_master->group_needs_update();
        }
    }
}

/**
 *  Shows the "Open" file dialog, if not within an NSM session.  Otherwise,
 *  import_midi_into_session() is called.
 */

bool
qsmainwnd::show_open_file_dialog (std::string & selectedfile)
{
    bool result = false;
    if (check())
    {
        result = show_open_midi_file_dialog(this, selectedfile);
        if (result)
            stop();
    }
    return result;
}

/**
 *  For importing a playlist file and all of the songs it contains.
 */

void
qsmainwnd::import_playlist ()
{
    std::string sourcepath;
    bool ok = show_playlist_dialog(this, sourcepath, OpeningFile);
    if (ok)
    {
        std::string destdir = rc().home_config_directory();
        std::string cfgpath;
        std::string midipath;
        std::string midisubdir = "playlists";
        std::string midibase = filename_base(sourcepath, true); /* no ext */
        midisubdir = pathname_concatenate(midisubdir, midibase);
        ok = session()->make_path_names(destdir, cfgpath, midipath, midisubdir);
        if (ok)
        {
            ok = cb_perf().import_playlist(sourcepath, cfgpath, midipath);
            if (ok)
            {
                rc().set_imported_playlist(sourcepath, midipath);
                if (! cmdlineopts::write_options_files())
                    session_message("Configuration write failed");

                if (use_nsm())
                {
                    session_message("Restart via NSM UI needed");
                }
                else
                {
                    session_message("Restarting with imported playlist");
                    signal_for_restart();       /* "reboot" the application */
                }
            }
        }
    }
}

/**
 *  Opens the dialog to request a playlist.  This action should not be allowed
 *  in an NSM session; instead, a playlist can be imported. This is a slot,
 *  which calls a member function that callers can call directly and get a
 *  boolean status, unlike this function.
 */

void
qsmainwnd::show_open_list_dialog ()
{
    if (check())
        (void) open_list_dialog();
}

bool
qsmainwnd::open_list_dialog ()
{
    std::string fname;
    bool result = show_playlist_dialog(this, fname, OpeningFile);
    if (result)
    {
        result = not_nullptr(m_playlist_frame);
        if (result)
        {
            cb_perf().playlist_activate(true);
            rc().playlist_active(true);             /* ditto            */
            refresh_captions();                     /* ditto            */
            result = m_playlist_frame->load_playlist(fname);
            if (! result)
                show_error_box(cb_perf().playlist_error_message());
        }
    }
    return result;
}

/**
 *  This function prompts the user for a directory to be used as the base
 *  directory for a play-list sub-list.
 */

std::string
qsmainwnd::specify_playlist_folder (const std::string & defalt)
{
    std::string result;
    std::string temp = defalt;
    std::string prompt = "Select directory for the MIDI files";
    bool ok = show_folder_dialog(this, temp, prompt, true); /* force home   */
    if (ok)
        result = temp;

    return result;
}

/**
 *  This function lets one select a directory and type in a file-name for
 *  a playlist file at the beginning of its creation.
 */

bool
qsmainwnd::specify_list_dialog ()
{
    bool result = false;
    std::string fname = rc().playlist_filespec();
    if (use_nsm())
    {
        // TODO
    }
    else
    {
        std::string prompt =
            "Select a directory and type a base name for the playlist";

        bool ok = show_file_dialog
        (
            this, fname, prompt,
            "Playlist file (*.playlist);;All files (*)",
            SavingFile, NormalFile, ".playlist"
        );
        if (ok)
        {
            fname = file_extension_set(fname, ".playlist");
            rc().playlist_filename(fname);
            rc().auto_playlist_save(true);
            rc().auto_rc_save(true);
            result = not_nullptr(m_playlist_frame);
            if (result)
            {
                result = m_playlist_frame->load_playlist(fname);
                if (! result)
                    show_error_box(cb_perf().playlist_error_message());
            }
        }
    }
    return result;
}

/**
 *  Opens the dialog to save a playlist file.  This action should be allowed
 *  in an NSM session, but defaults to the configuration directory.
 *
 *  NOT YET CONNECTED.
 */

void
qsmainwnd::show_save_list_dialog ()
{
    if (check())
        (void) save_list_dialog();
}

bool
qsmainwnd::save_list_dialog ()
{
    std::string fname = rc().playlist_filename();
    bool result = show_playlist_dialog(this, fname, SavingFile);
    if (result)
    {
        fname = file_extension_set(fname, ".playlist");
        result = cb_perf().save_playlist(fname);
        if (result)
        {
            /* performer will handle rc().playlist_filename(fname) */
        }
        else
            show_error_box(cb_perf().playlist_error_message());
    }
    return result;
}

/**
 *  Opens the dialog to request a mutegroups file.
 *
 *  NOT YET CONNECTED.
 */

void
qsmainwnd::show_open_mutes_dialog ()
{
    (void) open_mutes_dialog();
}

bool
qsmainwnd::open_mutes_dialog ()
{
    std::string fname;
    bool result = show_file_dialog
    (
        this, fname, "Open mute-groups file",
        "Mutes-groups (*.mutes);;All (*)", OpeningFile, ConfigFile
    );
    if (result)
    {
        result = not_nullptr(m_mute_master);
        if (result)
        {
            result = m_mute_master->load_mutegroups(fname);
            if (result)
            {
                fname = filename_base(fname);
                rc().mute_group_filename(fname);
                rc().mute_group_file_active(true);
                m_dialog_prefs->sync();             /* also call apply()? */
            }
            else
                show_error_box("Mute-groups loading error");  // TODO
        }
        else
        {
            // what to do?
        }
    }
    return result;
}

/**
 *  Not yet connected.
 */

void
qsmainwnd::show_save_mutes_dialog ()
{
    if (check())
        (void) save_mutes_dialog();
}

/**
 *  Called by qmutemaster::slot_save().
 */

bool
qsmainwnd::save_mutes_dialog (const std::string & basename)
{
    std::string fname = basename;
    bool result = show_file_dialog
    (
        this, fname, "Save mute-groups file",
        "Mutes-groups (*.mutes);;All (*)", SavingFile, ConfigFile, ".mutes"
    );
    if (result)
    {
        result = not_nullptr(m_mute_master);
        if (result)
        {
            /*
             * Guarantee the '.mutes' extension.
             */

            fname = file_extension_set(fname, ".mutes");
            result = m_mute_master->save_mutegroups(fname);
            if (result)
            {
                rc().mute_group_filename(fname);
                m_dialog_prefs->sync();             /* also call apply()? */
            }
            else
                show_error_box("Mute-groups saving error");
        }
        else
        {
            // what to do?
        }
    }
    return result;
}

/**
 *  Update all of the children.  Doesn't seem to work for the edit frames, may
 *  have to recreate them, or somehow hook in the new sequence objects (as
 *  pointers, not references).  Probably an issue to be ignored; the user will
 *  have to close and reopen the pattern editor(s).
 *
 *  Also sets the current file-name and the last-used directory to the ones
 *  just loaded.
 */

bool
qsmainwnd::open_file (const std::string & fn)
{
    bool result = false;
    if (check())
    {
        if (not_nullptr(m_mute_master))
            m_mute_master->reset();

        std::string errmsg;
        result = cb_perf().read_midi_file(fn, errmsg);
        if (result)
        {
            remove_all_editors();                   /* moved from below     */
            redo_live_frame();
            if (not_nullptr(m_song_frame64))
            {
                m_song_frame64->update_sizes();
                m_song_frame64->reset_zoom();
            }

            if (not_nullptr(m_perfedit))
                m_perfedit->update_sizes();

            /*
             * The tabbed edit frame is automatically removed if no other
             * seq-edit is open.
             *
             *      remove_all_editors();           // moved to above       //
             */

            set_ppqn_text(cb_perf().ppqn());
            if (! use_nsm())                    /* does this menu exist?    */
            {
                /*
                 * Just because we open a file doesn't mean it needs to be
                 * saved.
                 *
                 * enable_save(file_writable(fn));
                 */

                enable_save(false);
                update_recent_files_menu();
            }
            if (not_nullptr(m_session_frame))
            {
                m_session_frame->reload_song_info();
                song_path(fn);
                last_used_dir(rc().last_used_dir());
            }
            if (not_nullptr(m_mute_master))
                m_mute_master->reload_mute_groups();

            if (cb_perf().port_map_error())             /* ca 2023-06-01    */
            {
                std::string msg =
                    "Unavailable port(s) specified in MIDI file. "
                    "Perhaps modify MIDI file to specify available ports. "
                    ;
                msg += cb_perf().error_messages();

                bool yes = show_error_box_ex(msg, false);
                if (yes)
                    cb_perf().store_io_maps_and_restart();
            }
            cb_perf().unmodify();
            m_is_title_dirty = true;
        }
        else
        {
            show_error_box(errmsg);
            update_recent_files_menu();
        }
    }
    return result;
}

/*
 *  Reinitialize the "Live" frame.  Reconnect its signal, as we've made a new
 *  object.
 */

void
qsmainwnd::redo_live_frame ()
{
    if (not_nullptr(m_live_frame))
    {
        ui->LiveTabLayout->removeWidget(m_live_frame);
        delete m_live_frame;
    }
    m_live_frame = new (std::nothrow) qslivegrid
    (
        cb_perf(), this, screenset::unassigned(), ui->LiveTab
    );
    if (not_nullptr(m_live_frame))
    {
        ui->LiveTabLayout->addWidget(m_live_frame);
        connect_editor_slots();     /* external pattern editor window   */
        connect                     /* external live frame window       */
        (
            m_live_frame, SIGNAL(signal_live_frame(int)),
            this, SLOT(load_live_frame(int))
        );
        m_live_frame->show();

        /*
         * This is not necessary.  And it causes copies painter errors
         * since it bypasses paintEvent().  If we do need to redraw, call
         * m_live_frame->repaint() instead.
         *
         *  m_live_frame->redraw();
         */
    }
}

void
qsmainwnd::update_window_title (const std::string & fn)
{
    std::string itemname = fn.empty() ? cb_perf().main_window_title() : fn ;
    itemname += " [*]";                             /* required by Qt 5     */

    QString fname = qt(itemname);
    setWindowTitle(fname);                          /* title must come 1st  */
    setWindowModified(cb_perf().modified());        /* perhaps show the '*' */
}

/**
 *  Toggles the recording of the live song control done by the musician.
 *  This functionality currently does not have a key devoted to it,
 *  nor is it a saved setting. But it has a MIDI automation slot, mod_bbt_hms.
 *
 *      m_tick_time_as_bbt = ! m_tick_time_as_bbt;
 *
 *  See the calculations header file.
 */

void
qsmainwnd::toggle_time_format (bool /*on*/)
{

    m_tick_time_format = next_time_format(m_tick_time_format);
    update_time(cb_perf().get_tick());
    cb_perf().last_automation_slot(automation::slot::mod_bbt_hms, false);
}

/**
 *  See the calculations header file.
 */

void
qsmainwnd::update_time (midipulse tick)
{
    std::string t;
    if (m_tick_time_format == timeformat::bbt)
        t = cb_perf().pulses_to_measure_string(tick);
    else if (m_tick_time_format == timeformat::hms)
        t = cb_perf().pulses_to_time_string(tick);
    else
        t = pulses_to_string(tick);

    ui->btnBBTHMS->setText(qt(t));
}

void
qsmainwnd::load_session_frame ()
{
    if (is_nullptr(m_session_frame))
    {
        qsessionframe * qsf = new (std::nothrow) qsessionframe
        (
            cb_perf(), this, ui->SessionTab
        );
        if (not_nullptr(qsf))
        {
            ui->SessionTabLayout->addWidget(qsf);
            m_session_frame = qsf;
        }
    }
}

/**
 *  Handles resetting the performer's play-set to the current set.
 */

void
qsmainwnd::reset_sets ()
{
    cb_perf().reset_playset();
}

void
qsmainwnd::remove_set_master ()
{
    if (not_nullptr(m_set_master))
    {
        delete m_set_master;
        m_set_master = nullptr;
    }
}

/**
 *  The debug statement shows us that the main-window size starts at
 *  920 x 680, goes to 800 x 480 (unscaled) briefly, and then back to
 *  920 x 680.
 */

void
qsmainwnd::conditional_update ()
{
    if (session_close())
    {
        m_timer->stop();
        close();
        return;
    }
    if (session_save())
        (void) save_session();

    int active_screenset = int(cb_perf().playscreen_number());
    std::string b = "#";
    b += std::to_string(active_screenset);
    b += " / ";

    /*
     * b += std::to_string(cb_perf().screenset_count());
     */

    b += std::to_string(cb_perf().screenset_active_count());
    ui->entry_active_set->setText(qt(b));
    if (ui->button_keep_queue->isChecked() != cb_perf().is_keep_queue())
        ui->button_keep_queue->setChecked(cb_perf().is_keep_queue());

    if (m_song_mode != cb_perf().song_mode())
    {
        m_song_mode = cb_perf().song_mode();
        show_song_mode(m_song_mode);
    }
    if (m_is_looping != cb_perf().looping())
    {
        m_is_looping = cb_perf().looping();
        ui->btnLoop->setChecked(m_is_looping);
    }

    midipulse tick = cb_perf().get_tick();
    if (tick != m_previous_tick)
    {
        /*
         * Calculate the current time, and display it.  Update beat indicator.
         */

        m_previous_tick = tick;
        if (not_nullptr(m_beat_ind))
        {
            update_time(tick);
            m_beat_ind->update();
        }
    }
    if (m_is_title_dirty)
    {
        (void) refresh_captions();
        update_window_title();          /* puts current MIDI file in title  */
    }
    update_play_status();
    if (! m_shrunken)
    {
        if (m_is_playing_now)
        {
            long delta = cb_perf().delta_us();
            if (delta != 0)
            {
                std::string dus = std::to_string(int(delta));
                ui->txtUnderrun->setText(qt(dus));
            }
        }
        else
            ui->txtUnderrun->setText("-");
    }
    if (cb_perf().tap_bpm_timeout())
        set_tap_button(0);
}

/**
 *  Prompts the user to save the MIDI file.  Check if the file has been
 *  modified.  If modified, ask the user whether to save changes.
 *
 * \return
 *      Returns true if the file was saved or the changes were "discarded" by
 *      the user.
 */

bool
qsmainwnd::check ()
{
    bool result = false;
    if (cb_perf().modified() && ! use_nsm())
    {
        int choice = m_msg_save_changes->exec();
        switch (choice)
        {
        case QMessageBox::Save:

            result = save_file();
            break;

        case QMessageBox::Discard:

            cb_perf().unmodify();       /* avoid saving in save_session()   */
            rc().clear_midi_filename();
            result = true;
            break;

        case QMessageBox::Cancel:
        default:

            break;
        }
    }
    else
        result = true;

    return result;
}

/**
 *  Prompts for a MIDI file-name, returning it as, what else, a C++ std::string.
 *
 * \param prompt
 *      The prompt to display.
 *
 * \return
 *      Returns the name of the file, which will include the path to the file.
 *      If empty, the user cancelled.
 */

std::string
qsmainwnd::midi_filename_prompt
(
    const std::string & prompt,
    const std::string & file,
    bool promptoverwrite
)
{
    std::string result = file.empty() ? rc().last_used_dir() : file ;
    bool ok = show_file_dialog
    (
        this, result, prompt,
        "MIDI files (*.midi *.mid);;All files (*)",
        SavingFile, NormalFile, ".midi", promptoverwrite
    );
    if (ok)
    {
        // nothing yet
    }
    else
        result.clear();

    return result;
}

/**
 *  Prompts for an 'rc' file name.
 *
 * \param prompt
 *      The prompt to display.
 *
 * \return
 *      Returns the name of the file, which will include the path to the file.
 *      If empty, the user cancelled.
 */

std::string
qsmainwnd::project_folder_prompt
(
    const std::string & prompt
)
{
    std::string result;
    bool ok = show_folder_dialog( this, result, prompt, true); /* force home */
    if (ok)
    {
        // nothing yet
    }
    else
        result.clear();

    return result;
}

/**
 *  We were passing true to performer::clear_all() to clear the playlist as
 *  well.  However, that doesn't clear the playlist frame, and the user may
 *  want to build a new tune to add to the playlist.
 */

void
qsmainwnd::new_file ()
{
    if (check() && cb_perf().clear_all())           /* don't clear playlist */
    {
        stop();                                     /* ca 2023-12-11        */
        enable_save(false);                         /* no save until change */
        redo_live_frame();
        remove_all_editors();
        if (not_nullptr(m_song_frame64))
            m_song_frame64->set_dirty();            /* refresh empty song   */

        (void) cb_perf().reset_mute_groups();       /* no modify() call     */
        cb_perf().song_mode(false);
        m_song_mode = cb_perf().song_mode();
        show_song_mode(m_song_mode);
        if (! usr().is_buss_override())
            ui->cmb_global_bus->setCurrentIndex(0);

        if (not_nullptr(m_mute_master))
            m_mute_master->group_needs_update();

        std::string nofile;
        song_path(nofile);
        rc().clear_midi_filename();                 /* no file in force yet */
        reset_ppqn();                               /* restore startup PPQN */
        m_is_title_dirty = true;
    }
}

/**
 *  This option will simply empty or reset the current file, after user
 *  confirmation.  According to NSM protocol, it cannot allow the user to
 *  create a new project/file in another location.  All this function does is
 *  set the file-name, if supplied, to be used later to save the MIDI file to
 *  the current NSM session.
 *
 *  After setting the file name, the code of the normal new_file() function is
 *  called, but without prompting to save the current MIDI file.  Any playlist
 *  loaded is also cleared from memory.
 *
 *  From the NSM API:
 *
 *      This option may empty/reset the current file or project (possibly
 *      after user confirmation). UNDER NO CIRCUMSTANCES should it allow the
 *      user to create a new project/file in another location.
 */

void
qsmainwnd::new_session ()
{
    if (use_nsm())
    {
        /*
         * We need show only the base name of the file.
         */

        std::string tune_name = rc().midi_filename();
        std::string path, defname;
        if (tune_name.empty())
            tune_name = s_default_tune;

        (void) filename_split(tune_name, path, defname);
        std::string text = qt_get_string
        (
            this, "Session MIDI File",              /* parent and title     */
            "MIDI FIle Base Name",                  /* input field label    */
            defname                                 /* default text         */
        );
        bool ok = ! text.empty();
        if (ok)
        {
            if (cb_perf().clear_all())              /* like new_file()      */
            {
                m_is_title_dirty = true;
                redo_live_frame();
                remove_all_editors();

                /*
                 * TODO: consolidate
                 */

                (void) cb_perf().reset_mute_groups();  /* no modify() call  */
                cb_perf().song_mode(false);
                m_song_mode = cb_perf().song_mode();
                show_song_mode(m_song_mode);
                reset_ppqn();                       /* restore startup PPQN */
                if (not_nullptr(m_mute_master))
                    m_mute_master->group_needs_update();
            }
            if (text.empty())
            {
                file_message("Session MIDI file", "Cleared");
            }
            else
            {
                std::string filenamebase = text;
                rc().session_midi_filename(filenamebase);
                file_message("Session MIDI file", rc().midi_filename());
            }
        }
    }
    else
    {
        // illegal
    }
}

/**
 *  This option, for NSM usage, saves the current file in the NSM location
 *  specified by the NSM "open" message.  According to NSM protocol, it cannot
 *  offer to play the file in another location.  For that purpose, see the
 *  "Export" menu entry.
 *
 *  The question here is what we want to save.  Here are the candidates:
 *
 *      -   The current MIDI file, if any.
 *      -   The "rc" file, along with any "ctrl", "mutes", and "playlist"
 *          files it specifies.
 *      -   The "usr" file.  Normally saved only if --user-save is specified.
 *
 *  I think this action should unconditionaly save them all.  No prompting.
 */

bool
qsmainwnd::save_session ()
{
    bool result = false;
    if (use_nsm())
    {
        if (not_nullptr(session()))
        {
            std::string msg;
            result = session()->save_session(msg);
            if (result)
                enable_save_update(false);
            else
                show_error_box(msg);
        }
    }
    else
    {
        result = save_file();
    }
    return result;
}

void
qsmainwnd::enable_save_update (bool flag)
{
    enable_save(flag);                          /* disable "File / Save"    */
    update_all_editors_titles(flag);            /* update title bars        */
    cb_perf().unmodify();                       /* avoid saving later       */
    m_is_title_dirty = true;
}

bool
qsmainwnd::save_file (const std::string & fname, bool updatemenu)
{
    bool result = false;
    std::string filename = fname.empty() ? rc().midi_filename() : fname ;
    if (filename.empty())
    {
        result = save_file_as();
    }
    else
    {
        bool save_it = true;
        bool is_wrk = file_extension_match(filename, "wrk");
        if (is_wrk)
        {
            std::ostringstream os;
            std::string wrkname = filename;
            filename = file_extension_set(filename, ".midi");
            os
                << "Saving the Cakewalk WRK file " << wrkname
                << " in Seq66 format as " << filename
                ;
            save_it = report_message(os.str(), true);
        }
        if (save_it)
        {
            std::string errmsg;
            result = write_midi_file(cb_perf(), filename, errmsg);
            if (result)
            {
                std::string path = filename_path(filename);
                if (! path.empty())
                {
                    last_used_dir(path);
                    rc().last_used_dir(path);
                }
                enable_save_update(false);
                song_path(filename);
                if (updatemenu)                 /* or ! use_nsm()           */
                    update_recent_files_menu(); /* add the recent file-name */
            }
            else
                show_error_box(errmsg);
        }
    }
    if (result)
        m_is_title_dirty = true;

    return result;
}

bool
qsmainwnd::save_file_as ()
{
    bool result = false;
    std::string prompt = use_nsm() ?
        "Export MIDI file from session as..." : "Save MIDI file as..." ;

    std::string currentfile = rc().midi_filename();
    bool is_wrk = file_extension_match(currentfile, "wrk");
    if (is_wrk)
        currentfile = file_extension_set(currentfile, ".midi");

    std::string filename = midi_filename_prompt(prompt, currentfile, true);
    if (filename.empty())
    {
        // no code, the user cancelled
    }
    else
    {
        result = save_file(filename);
        if (result)
        {
            enable_save(false);                 /* disable "File / Save"    */
            rc().midi_filename(filename);
        }
    }
    return result;
}

/**
 *  Prompts for a file-name, then exports the current tune as a standard
 *  MIDI file, stripping out the Seq66 SeqSpec information.  Does not
 *  update the the current file-name, but does update the recent-file
 *  information at this time.  It does not preserve the triggers.
 *  This function is equivalent to export_song(), except it calls midifile ::
 *  write() instead of midifile :: write_song().
 *
 * \param fname
 *      The full path-name to the file to be written.  If empty (the default),
 *      then the user is prompted for the file-name.
 *
 * \return
 *      Returns true if the file was successfully written.
 */

bool
qsmainwnd::export_file_as_midi (const std::string & fname)
{
    bool result = false;
    std::string filename;
    if (fname.empty())
    {
        std::string prompt = "Export file as standard MIDI...";
        filename = midi_filename_prompt(prompt, "", true);
    }
    else
        filename = fname;

    if (filename.empty())
    {
        /*
         * Maybe later, add some kind of warning dialog.
         */
    }
    else
    {
        midifile f(filename, choose_ppqn());
        result = f.write(cb_perf(), false);           /* no SeqSpec       */
        if (! result)
            show_error_box(f.error_message());
    }
    return result;
}

bool
qsmainwnd::export_project (const std::string & fname)
{
    bool result = false;
    std::string foldername;
    if (fname.empty())
    {
        std::string prompt = "Export project configuration...";
        foldername = project_folder_prompt(prompt);
    }
    else
        foldername = fname;

    if (foldername.empty())
    {
        /*
         * Maybe later, add some kind of warning dialog.
         */
    }
    else
    {
        if (not_nullptr(session()))
        {
            std::string selectedfile = rc().config_filename();
            bool ok = session()->export_session_configuration
            (
                foldername, selectedfile
            );
            if (ok)
            {
                if (use_nsm())
                {
                }
                else
                {
                }
            }
            else
            {
                std::string msg = "Could not export to " + foldername;
                show_error_box(msg);
            }
        }
    }
    return result;
}

/**
 *  Prompts for a file-name, then exports the current tune as a standard
 *  MIDI file, stripping out the Seq66 SeqSpec information.  Does not
 *  update the current file-name, but does update the the recent-file
 *  information at this time.
 *
 *  This function is ESSENTIALLY EQUIVALENT to export_file_as_midi()!!!
 *
 * \param fname
 *      The full path-name to the file to be written.  If empty (the default),
 *      then the user is prompted for the file-name.
 *
 * \return
 *      Returns true if the file was successfully written.
 */

bool
qsmainwnd::export_song (const std::string & fname)
{
    bool result = false;
    std::string filename;
    if (fname.empty())
    {
        std::string prompt = "Export Song...";
        filename = midi_filename_prompt(prompt, "", true);
    }
    else
        filename = fname;

    if (filename.empty())
    {
        /*
         * Maybe later, add some kind of warning dialog.
         */
    }
    else
    {
        midifile f(filename, choose_ppqn());
        bool result = f.write_song(cb_perf());
        if (result)
        {
            if (rc().add_recent_file(filename))
                update_recent_files_menu();
        }
        else
            show_error_box(f.error_message());
    }
    return result;
}

void
qsmainwnd::import_midi_into_set ()
{
    std::string selectedfile;
    bool selected = show_import_midi_file_dialog(this, selectedfile);
    if (selected)
    {
        QString path = qt(selectedfile);
        if (! path.isEmpty())
        {
            try
            {
                int setno = int(cb_perf().playscreen_number());
                std::string fn = path.toStdString();
                bool is_wrk = file_extension_match(fn, "wrk");
                midifile * f = is_wrk ?
                    new (std::nothrow) wrkfile(fn, choose_ppqn()) :
                    new (std::nothrow) midifile(fn, choose_ppqn())
                    ;

                if (f->parse(cb_perf(), setno, true))  /* true-->importing  */
                {
                    ui->spinBpm->setDecimals(usr().bpm_precision());
                    ui->spinBpm->setSingleStep(usr().bpm_step_increment());

                    /*
                     * ui->spinBpm->setValue(cb_perf().bpm());
                     */

                    set_beats_per_minute(cb_perf().bpm(), true);
                    update_bank(setno);
                    (void) refresh_captions();
                }
            }
            catch (...)
            {
                std::string p = path.toStdString();
                std::string msg = "Error reading MIDI data from file: " + p;
                show_error_box(msg);
            }
        }
    }
}

/*
 *  We do not want to save any configuration after the import.  We need to
 *  restart the app to load the new configuration; we tell the user that this
 *  needs to be done..
 */

/**
 *  This version uses smanager::import_into_session(), which calls, among
 *  other things, copy_configuration(), which depends on rc().config_files()
 *  which will not have the same file-name entries as the import source
 *  directory.
 */

void
qsmainwnd::import_project ()
{
    std::string selecteddir;
    std::string selectedfile;
    bool selected = show_select_project_dialog(this, selecteddir, selectedfile);
    if (selected && not_nullptr(session()))
    {
        if (session()->import_into_session(selecteddir, selectedfile))
        {
            rc().disable_save_list();           /* save no configs at exit  */
            if (use_nsm())
            {
                std::string msg = "Stop and then restart Seq66 in NSM GUI";
                qt_info_box(this, msg);
            }
            else
            {
                session_message("Restarting with imported configuration");
                signal_for_restart();           /* "reboot" the application */
            }
        }
        else
        {
            std::string msg = "Could not import from " + selecteddir;
            show_error_box(msg);
        }
    }
}

void
qsmainwnd::show_qsabout ()
{
    if (not_nullptr(m_dialog_about))
        m_dialog_about->show();
}

void
qsmainwnd::show_qsbuildinfo ()
{
    if (not_nullptr(m_dialog_build_info))
        m_dialog_build_info->show();
}

void
qsmainwnd::show_qsappinfo ()
{
    if (not_nullptr(m_dialog_app_info))
        m_dialog_app_info->show();
}

void
qsmainwnd::show_qslogview ()
{
    if (not_nullptr(m_dialog_log_view))
    {
        m_dialog_log_view->show();
        m_dialog_log_view->refresh();
    }
}

/**
 *  Loads a slightly compressed qseqeditframe64 for the selected
 *  sequence into the "Edit" tab.  It is compressed by hiding some of
 *  the buttons and by halving the height of the seqdata frame.
 *
 * \param seqid
 *      The slot value (0 to 1024) of the sequence to be edited.
 *
 * \warning
 *      Somehow, checking for not_nullptr(m_edit_frame) to determine whether
 *      to remove or add that widget causes the edit frame to not get created,
 *      and then the Edit tab is empty.
 *
 *  There are still some issues here:
 *
 *      -   Making sure that there is only one sequence editor window/tab
 *          per pattern.
 *      -   Removing the current song editor window/tab when another MIDI file
 *          is loaded.
 */

void
qsmainwnd::load_editor (int seqid)
{
    if (make_edit_frame(seqid))
        update();
}

bool
qsmainwnd::make_edit_frame (int seqid)
{
    seq::pointer s = cb_perf().get_sequence(seqid);
    bool result = bool(s);
    if (result)
    {
        if (not_nullptr(m_edit_frame))
        {
            ui->EditTabLayout->removeWidget(m_edit_frame);  /* no ptr check */
            delete m_edit_frame;                            /* hmmmmmmmmmmm */
        }
        m_edit_frame = new (std::nothrow) qseqeditframe64
        (
            cb_perf(), *s, ui->EditTab, true                /* short frame  */
        );
        result = not_nullptr(m_edit_frame);
        if (result)
        {
            ui->EditTabLayout->addWidget(m_edit_frame);
            m_edit_frame->show();
            ui->tabWidget->setCurrentIndex(Tab_Editor);
        }
    }
    return result;
}

void
qsmainwnd::remove_edit_tab_frame ()
{
    if (not_nullptr(m_edit_frame))
    {
        ui->tabWidget->setCurrentIndex(Tab_Live);
        ui->EditTabLayout->removeWidget(m_edit_frame);
        delete m_edit_frame;
        m_edit_frame = nullptr;
        ui->tabWidget->setTabEnabled(Tab_Editor, false);
    }
}

void
qsmainwnd::remove_event_tab_frame ()
{
    if (not_nullptr(m_event_frame))
    {
        ui->tabWidget->setCurrentIndex(Tab_Live);
        ui->EventTabLayout->removeWidget(m_event_frame);
        delete m_event_frame;
        m_event_frame = nullptr;
        ui->tabWidget->setTabEnabled(Tab_Events, false);
    }
}

/**
 *  This function first looks to see if a piano roll editor is already open
 *  for this sequence.  If so, we will not open the event-editor frame, to
 *  avoid conflicts.
 */

void
qsmainwnd::load_event_editor (int seqid)
{
    seq::pointer seq = cb_perf().get_sequence(seqid);
    bool ok = bool(seq);

#if defined DISALLOW_EDITOR_CONFLICT
    if (ok)
    {
        auto ei = m_open_editors.find(seqid);
        ok = ei == m_open_editors.end();                    /* 1 editor/seq */
    }
#endif

    if (ok)
    {
        if (make_event_frame(seqid))
        {
            ui->tabWidget->setTabEnabled(Tab_Events, true);
            ui->tabWidget->setCurrentIndex(Tab_Events);
            m_event_frame->set_initialized();
            update();
        }
    }
}

void
qsmainwnd::load_set_master ()
{
    qsetmaster * qsm = new (std::nothrow) qsetmaster
    (
        cb_perf(), this, ui->SetMasterTab
    );
    if (not_nullptr(qsm))
    {
        ui->SetsTabLayout->addWidget(qsm);
        m_set_master = qsm;
    }
}

void
qsmainwnd::load_mute_master ()
{
    qmutemaster * qsm = new (std::nothrow) qmutemaster
    (
        cb_perf(), this, ui->MuteMasterTab
    );
    if (not_nullptr(qsm))
    {
        ui->MutesTabLayout->addWidget(qsm);
        m_mute_master = qsm;
    }
}

/**
 *  Opens an external window for editing the sequence.  This window
 *  (qseqeditex with an embedded qseqeditframe64) is much more like the Gtkmm
 *  seqedit window, and somewhat more functional.  It has no parent widget,
 *  otherwise the whole big dialog will appear inside that parent.
 *
 *  We make sure the sequence exists.  We should consider creating it if it
 *  does not exist.  So many features, so little time.
 *
 * \warning
 *      We have to make sure the pattern ID is valid.  Somehow, we can
 *      double-click on the qsmainwnd's set/bank roller and get this function
 *      called!  For now, we work around that bug.
 *
 * \param seqid
 *      The slot value (0 to 1024) of the sequence to be edited.
 */

void
qsmainwnd::load_qseqedit (int seqid)
{
    bool isactive = cb_perf().is_seq_active(seqid);
    if (! isactive)
        isactive = cb_perf().is_metronome(seqid);       /* a special case   */

    if (isactive)
    {
        auto ei = m_open_editors.find(seqid);
        if (ei == m_open_editors.end())
        {
            qseqeditex * ex = new (std::nothrow) qseqeditex
            (
                cb_perf(), seqid, this
            );
            if (not_nullptr(ex))
            {
                auto p = std::make_pair(seqid, ex);
                m_open_editors.insert(p);
                ex->show();
            }
        }
        else
        {
            /*
             *  Try to raise the already open pattern-editor.
             */

            qseqeditex * ed { ei->second };
            ed->setWindowState
            (
                (windowState() & ~Qt::WindowMinimized) | Qt::WindowActive
            );
#if defined SEQ66_PLATFORM_WINDOWS
            ed->activateWindow();
#else
            ed->raise();
#endif
        }
    }
}

/**
 *  Compare to qslivegrid::new_sequence(). This function is called
 *  from the song window's name column.
 */

void
qsmainwnd::load_qseqedit_ex (int seqno, bool active)
{
    if (active)
    {
        load_qseqedit(seqno);
    }
    else
    {
        if (cb_perf().request_sequence(seqno))          /* new_sequence()   */
        {
            msgprintf(msglevel::status, "New Pattern %d", int(seqno));
            load_qseqedit(seqno);

            /*
             * alter_sequence(seqno);                   // adds a grid button
             * m_parent->remove_editor(m_current_seq);  // issue #93
             */
        }

    }
}

/**
 *  Removes the editor window from the list.  This function is called by the
 *  editor window to tell its parent (this) that it is going away.  Note that
 *  this does not delete the editor, it merely removes the pointer to it.
 *
 * \param seqid
 *      The sequence number that the editor represented.
 */

void
qsmainwnd::remove_editor (int seqno)
{
    auto ei = m_open_editors.find(seqno);
    if (ei != m_open_editors.end())
    {
        qseqeditex * qep = ei->second;      /* save the pointer             */
        m_open_editors.erase(ei);
        if (not_nullptr(qep))
            qep->close();                   /* just signal to close         */

        /*
         * Deleting this pointer makes qseq66 segfault, and valgrind doesn't
         * seem to show any leak.  Commented out.  This fixes issue #4.  It
         * also needs to be backported to Sequencer64.
         *
         * qseqeditex * qep = ei->second;   // save the pointer
         * if (not_nullptr(qep))
         *     delete qep;                  // delete the pointer
         */
    }
}

/**
 *  Centralizes removal of all windows. This is needed in case of a restart
 *  operation with external live frames and external song editor. Some windows
 *  were left open during a restart, causing a seqfault or other abort.
 *
 *  See closeEvent(), quit(), and ~qsmainwnd().
 */

void
qsmainwnd::remove_everything ()
{
    remove_all_editors();
    remove_qperfedit();
    remove_all_live_frames();
    remove_set_master();
}

/**
 *  Uses the standard "associative-container erase-remove idiom".  Otherwise,
 *  the current iterator is invalid, and a segfault results in the top of the
 *  for-loop.  Another option with C++11 is "ci = m_open_editors.erase(ei)".
 */

void
qsmainwnd::remove_all_editors ()
{
    remove_edit_tab_frame();
    remove_event_tab_frame();
    remove_ex_editors();
}

/**
 *  We need to remove editors when loading a file, as well.
 */

void
qsmainwnd::remove_ex_editors ()
{
    for
    (
        auto ei = m_open_editors.begin();
        ei != m_open_editors.end(); /* ++ei */
    )
    {
        qseqeditex * qep = ei->second;      /* save the pointer             */
        m_open_editors.erase(ei++);         /* remove pointer, inc iterator */
        if (not_nullptr(qep))
            qep->close();                   /* just signal to close         */
    }
}

void
qsmainwnd::update_all_editors_titles (bool modified)
{
    for (auto & qed : m_open_editors)
        qed.second->set_title(modified);
}

/**
 * \param on
 *      Disabled for now.
 */

void
qsmainwnd::load_qperfedit (bool /*on*/)
{
    if (is_nullptr(m_perfedit))
    {
        qperfeditex * ex = new (std::nothrow) qperfeditex(cb_perf(), this);
        if (not_nullptr(ex))
        {
            m_perfedit = ex;
            hide_qperfedit(false);

            /*
             * Leave it enabled now to do show versus hide to avoid a weird
             * segfault.
             *
             * ui->btnPerfEdit->setEnabled(false);
             */

            qperfroll * pr = m_perfedit->perf_roll();
            if (not_nullptr(pr))
            {
                connect         // standalone sequence editor
                (
                    pr, SIGNAL(signal_call_editor_ex(int, bool)),
                    this, SLOT(load_qseqedit_ex(int, bool))
                );
            }

            qperfnames * pn = m_perfedit->perf_names();
            if (not_nullptr(pn))
            {
                connect         // standalone sequence editor
                (
                    pn, SIGNAL(signal_call_editor_ex(int, bool)),
                    this, SLOT(load_qseqedit_ex(int, bool))
                );
            }
        }
    }
    else
        hide_qperfedit();
}

/**
 *  Shows or hides the external performance editor window.  We use to just
 *  delete it, but somehow this started causing a segfault when X-ing
 *  (closing) that window.  So now we just keep it around until the
 *  application is exited.
 *
 * \param hide
 *      If true, the performance editor is unconditionally hidden.  Otherwise,
 *      it is shown if hidden, or hidden if showing.  The default value is
 *      false.
 */

void
qsmainwnd::hide_qperfedit (bool hide)
{
    if (not_nullptr(m_perfedit))
    {
        if (hide)
        {
            m_perfedit->hide();
            m_perf_frame_visible = false;
        }
        else
        {
            if (m_perf_frame_visible)
                m_perfedit->hide();
            else
                m_perfedit->show();

            m_perf_frame_visible = ! m_perf_frame_visible;
        }
    }
}

/**
 *  Removes the single song editor window.  This function is called by the
 *  editor window to tell its parent (this) that it is going away.
 */

void
qsmainwnd::remove_qperfedit ()
{
    if (not_nullptr(m_perfedit))
    {
        qperfeditex * tmp = m_perfedit;
        m_perfedit = nullptr;
        delete tmp;
        ui->btnPerfEdit->setEnabled(true);
    }
}

/**
 *  Opens an external live frame.  It has no parent widget, otherwise the whole
 *  big dialog will appear inside that parent.
 *
 * \param ssnum
 *      The screen-set value (0 to 31) of the live-frame to be displayed.
 */

void
qsmainwnd::load_live_frame (int ssnum)
{
    if (ssnum >= 0 && ssnum < cb_perf().screenset_max())
    {
        auto ei = m_open_live_frames.find(ssnum);
        if (ei == m_open_live_frames.end())
        {
            qliveframeex * ex = new (std::nothrow) qliveframeex
            (
                cb_perf(), ssnum, this
            );
            if (not_nullptr(ex))
            {
                auto p = std::make_pair(ssnum, ex);
                m_open_live_frames.insert(p);
                ex->show();
            }
        }
    }
}

/**
 *  Removes the live frame window from the list.  This function is called by
 *  the live frame window to tell its parent (this) that it is going away.
 *  Note that this does not delete the editor, it merely removes the pointer
 *  to it.
 *
 * \param ssnum
 *      The screen-set number that the live frame represented.
 */

void
qsmainwnd::remove_live_frame (int ssnum)
{
    auto ei = m_open_live_frames.find(ssnum);
    if (ei != m_open_live_frames.end())
        m_open_live_frames.erase(ei);
}

/**
 *  Uses the standard "associative-container erase-remove idiom".  Otherwise,
 *  the current iterator is invalid, and a segfault results in the top of the
 *  for-loop.  Another option with C++11 is "ci = m_open_editors.erase(ei)".
 */

void
qsmainwnd::remove_all_live_frames ()
{
    for (auto i = m_open_live_frames.begin(); i != m_open_live_frames.end() ; )
    {
        qliveframeex * lep = i->second;     /* save the pointer             */
        m_open_live_frames.erase(i++);      /* remove pointer, inc iterator */
        if (not_nullptr(lep))
            delete lep;                     /* delete the pointer           */
    }
}

void
qsmainwnd::update_ppqn_by_text (const QString & text)
{
    std::string temp = text.toStdString();
    if (ppqn_list().valid(temp))
    {
        int p = string_to_int(temp);
        if (cb_perf().change_ppqn(p))
        {
            set_ppqn_text(p);
            if (not_nullptr(m_song_frame64))
                m_song_frame64->set_guides();

            enable_save();
        }
    }
}

/**
 *  Sets the MIDI bus to use for output for the current set and its sequences.
 *  A convenience when dealing with one MIDI output device.  Must be applied
 *  individually to each set; this allows each set to drive a different buss.
 *
 * \param index
 *      The index into the list of available MIDI buses.  The drop-down has
 *      already been remapped (if port-mapping is active).
 */

void
qsmainwnd::update_midi_bus (int index)
{
    mastermidibus * mmb = cb_perf().master_bus();
    if (not_nullptr(mmb))
    {
        if (index == 0)
        {
            usr().midi_buss_override(null_buss());  /* for the "None" entry */
        }
        else
        {
            (void) cb_perf().ui_change_set_bus(index - 1);
            usr().midi_buss_override(bussbyte(index - 1), true);   /* user  */
            enable_save();
        }
    }
}

/**
 *  We could set the value using pow(2, blindex).
 */

void
qsmainwnd::update_beat_length (int blindex)
{
    int bl = beatwidth_list().ctoi(blindex);
    if (cb_perf().set_beat_width(bl, true))             /* a user change    */
    {
        enable_save();
        if (not_nullptr(m_song_frame64))                /* qperfedit in tab */
            m_song_frame64->set_beat_width(bl);

        if (not_nullptr(m_beat_ind))                    /* qsmaintime       */
            m_beat_ind->beat_width(bl);

        if (not_nullptr(m_edit_frame))                  /* qseqedit in tab  */
            m_edit_frame->update_draw_geometry();
    }
}

/**
 *  Sets the beats-per-measure for the beat indicator and the performer.
 *  Also sets the beat length for all sequences, and resets the number of
 *  measures, causing length to adjust to new b/m.
 *
 * \param bmindex
 *      Provides the index into the list of beats.  This number is one less
 *      than the actual beats-per-measure represent by that index.
 */

void
qsmainwnd::update_beats_per_measure (int bmindex)
{
    int bm = beats_per_bar_list().ctoi(bmindex);
    if (cb_perf().set_beats_per_measure(bm, true))      /* a user change    */
    {
        enable_save();
        if (not_nullptr(m_song_frame64))                /* qperfedit in tab */
            m_song_frame64->set_beats_per_measure(bm);

        if (not_nullptr(m_beat_ind))                    /* qsmaintime       */
            m_beat_ind->beats_per_measure(bm);

        if (not_nullptr(m_edit_frame))                  /* qseqedit in tab  */
            m_edit_frame->update_draw_geometry();
    }
}

/**
 *  If we've selected the edit tab, make sure it has something to edit.
 *
 * \warning
 *      Somehow, checking for not_nullptr(m_edit_frame) to determine whether
 *      to remove or add that widget causes the edit frame to not get created,
 *      and then the Edit tab is empty.
 */

void
qsmainwnd::tabWidgetClicked (int newindex)
{
    bool isnull = is_nullptr(m_edit_frame);
    seq::number seqid = cb_perf().first_seq();      /* seq in playscreen?   */
    if (isnull)
    {
        if (newindex == Tab_Editor)
        {
            bool ignore = false;
            if (seqid == seq::unassigned())         /* no, make a new one   */
            {
                /*
                 * This is too mysterious, and not sure we want to bother to
                 * update the live tab to show a new sequence.
                 *
                 * seqid = cb_perf().playscreen_offset();
                 * (void) cb_perf().new_sequence(seqid);
                 */

                ignore = true;
            }
            if (! ignore)
            {
                if (make_edit_frame(seqid))
                    update();
            }
        }
        else
        {
            // No code
        }
    }
    isnull = is_nullptr(m_event_frame);
    if (isnull)
    {
        if (newindex == Tab_Events)
        {
            bool ignore = false;
            if (seqid == seq::unassigned())         /* no, make a new one   */
            {
                /*
                 * This is too mysterious, and not sure we want to bother to
                 * update the live tab to show a new sequence.
                 *
                 * seqid = cb_perf().playscreen_offset();
                 * (void) cb_perf().new_sequence(seqid);
                 */

                ignore = true;
            }
            if (! ignore)
            {
                if (make_event_frame(seqid))
                {
                    ui->tabWidget->setTabEnabled(Tab_Events, true);
                    ui->tabWidget->setCurrentIndex(Tab_Events);
                    m_event_frame->set_initialized();
                    update();
                }
            }
        }
    }
}

/**
 *  First, make sure the sequence exists.  Consider creating it if it does not
 *  exist.
 */

bool
qsmainwnd::make_event_frame (int seqid)
{
    seq::pointer seqp = cb_perf().get_sequence(seqid);
    bool result = bool(seqp);
    if (result)
    {
        if (not_nullptr(m_event_frame))
        {
            ui->EventTabLayout->removeWidget(m_event_frame);
            delete m_event_frame;
        }
        m_event_frame = new (std::nothrow) qseqeventframe
        (
            cb_perf(), *seqp, ui->EventTab
        );
        if (not_nullptr(m_event_frame))
        {
            ui->EventTabLayout->addWidget(m_event_frame);
            m_event_frame->show();
        }
    }
    return result;
}

/**
 * Let's see if we can distinguish files with the same base name.
 */

void
qsmainwnd::update_recent_files_menu ()
{
    int count = rc().recent_file_count();
    if (count > 0)
    {
        bool ok = true;
        bool shorten = ! rc().full_recent_paths();
        for (int f = 0; f < count; ++f)
        {
            std::string shortname = rc().recent_file(f, shorten);
            if (! shortname.empty())
            {
                std::string longname = rc().recent_file(f, false);
                m_recent_action_list.at(f)->setText(qt(shortname));
                m_recent_action_list.at(f)->setData(qt(longname));
                m_recent_action_list.at(f)->setVisible(true);
            }
            else
            {
                ok = false;
                break;
            }
        }
        if (ok)
        {
            for (int fj = count; fj < rc().recent_file_max(); ++fj)
                m_recent_action_list.at(fj)->setVisible(false);

            ui->menuFile->insertMenu(ui->actionSave, m_menu_recent);
            m_menu_recent->setEnabled(true);
        }
    }
    else
        m_menu_recent->setEnabled(false);
}

void
qsmainwnd::create_action_connections ()
{
    for (int i = 0; i < rc().recent_file_max(); ++i)
    {
        QAction * action = new_qaction("", this);
        if (not_nullptr(action))
        {
            action->setVisible(false);
            QObject::connect
            (
                action, &QAction::triggered,
                this, &qsmainwnd::open_recent_file
            );
            m_recent_action_list.append(action);
        }
    }
}

/**
 *  Deletes the recent-files menu and recreates it, inserts it into the File
 *  menu.  Not sure why we picked create_action_menu() for the name of this
 *  function.
 */

void
qsmainwnd::create_action_menu ()
{
    if (not_nullptr(m_menu_recent) && m_menu_recent->isWidgetType())
        delete m_menu_recent;

    int count = rc().recent_file_max();
    m_menu_recent = new_qmenu("&Recent MIDI Files...", this);
    if (count > 0)
    {
        m_menu_recent->setEnabled(true);
        for (int i = 0; i < rc().recent_file_max(); ++i)
            m_menu_recent->addAction(m_recent_action_list.at(i));
    }
    else
        m_menu_recent->setEnabled(false);

    ui->menuFile->insertMenu(ui->actionSave, m_menu_recent);
}

/**
 *  Opens the selected recent file.
 */

void
qsmainwnd::open_recent_file ()
{
    QAction * action = qobject_cast<QAction *>(sender());
    if (not_nullptr(action) && check())
    {
        QString fname = QVariant(action->data()).toString();
        std::string actionfile = fname.toStdString();
        if (! actionfile.empty())
        {
            if (open_file(actionfile))
            {
                if (rc().add_recent_file(actionfile))   /* ca 2025-05-31    */
                    update_recent_files_menu();

                if (! usr().is_buss_override())
                    ui->cmb_global_bus->setCurrentIndex(0);

                if (not_nullptr(m_mute_master))
                    m_mute_master->group_needs_update();
            }
        }
    }
}

void
qsmainwnd::enable_reload_button (bool flag)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->enable_reload_button(flag);
}

/**
 *  Calls check(), and if it checks out (heh heh), remove all of the editor
 *  windows and then calls for an exit of the application.
 */

void
qsmainwnd::quit ()
{
    cb_perf().last_automation_slot(automation::slot::quit);
    if (! cb_perf().in_midi_learn())
    {
        if (use_nsm())
        {
            cb_perf().hidden(true);
            hide();
            m_session_mgr->send_visibility(false);
        }
        else
        {
            if (check())
            {
                remove_everything();                /* remove_all_editors() */
                QCoreApplication::exit();
            }
        }
    }
}

/**
 *  By experimenting, we see that the live frame gets all of the keystrokes.
 *  So we moved much of the processing to that class.  If the event isn't
 *  handled there, then qsmainwnd::handle_key_press() is called.
 *
 *  If we reimplement this handler, it is very important to call the base
 *  class implementation if the key is no acted on.
 *
 *  ca 2020-11-22 Refactoring keystroke handling between the main window and
 *  the live grid/frame.
 */

void
qsmainwnd::keyPressEvent (QKeyEvent * event)
{
    keystroke k = qt_keystroke(event, keystroke::action::press);
    bool done = handle_key_press(k);
    if (done)
        update();
    else
        QWidget::keyPressEvent(event);              /* event->ignore()?     */
}

void
qsmainwnd::keyReleaseEvent (QKeyEvent * event)
{
    keystroke k = qt_keystroke(event, keystroke::action::release);
    bool done = handle_key_release(k);
    if (done)
        update();
    else
        QWidget::keyReleaseEvent(event);            /* event->ignore()?     */
}

/**
 *  Handles some hard-wired keystrokes.  If they aren't handled, then MIDI
 *  control-key processing is performed.
 *
 *  The arrow keys support moving forward and backward through the playlists
 *  and the songs they specify.  These functions are also supported by the
 *  MIDI automation apparatus, but are not supported by the keystroke
 *  automation apparatus.  They are considered dedicated keys.
 *
 *  Note that changing the playlist name will cause a reupdate of all of the
 *  window, including the pattern buttons in qslivegrid, causing flickering of
 *  all armed pattern buttons.
 *
 *  Also note that we have switched from direct calls the performer playlist
 *  actions to using signals.  We have to use signals with MIDI control
 *  because of thread conflicts, so we might as well use them with the
 *  keystrokes as well.
 *
 * \param k
 *      Provides a wrapper for the key event.
 */

bool
qsmainwnd::handle_key_press (const keystroke & k)
{
    bool done = false;
    if (k.is_press())
    {
        playlist::action act = playlist::action::song;
        if (k.is_right())
        {
            act = playlist::action::next_song;
            cb_perf().last_automation_slot(automation::slot::playlist_song);
            done = true;
        }
        else if (k.is_left())
        {
            act = playlist::action::previous_song;
            cb_perf().last_automation_slot(automation::slot::playlist_song);
            done = true;
        }
        else if (k.is_down())
        {
            act = playlist::action::next_list;
            cb_perf().last_automation_slot(automation::slot::playlist);
            done = true;
        }
        else if (k.is_up())
        {
            act = playlist::action::previous_list;
            cb_perf().last_automation_slot(automation::slot::playlist);
            done = true;
        }

        int actcode = playlist::action_to_int(act);
        emit signal_song_action(actcode);
    }
    if (! done)
    {
        done = cb_perf().midi_control_keystroke(k);
        if (cb_perf().seq_edit_pending())
        {
            done = true;
        }
        else if (cb_perf().event_edit_pending())
        {
            done = true;
        }
    }
    return done;
}

/**
 *  See qslivegrid::handle_key_release().
 */

bool
qsmainwnd::handle_key_release (const keystroke & k)
{
    bool result = ! k.is_press();
    if (result)
        result = cb_perf().midi_control_keystroke(k);

    return result;
}

/**
 *  Implements the "panic button".
 */

void
qsmainwnd::panic ()
{
    if (cb_perf().panic())
    {
        ui->btnStop->setChecked(true);
        ui->btnPause->setChecked(true);
        ui->btnPlay->setChecked(true);
    }
}

/**
 *  Quickly changes to set 0.
 */

void
qsmainwnd::slot_set_home ()
{
    ui->spinBank->setValue(0);          /* update_bank(0);  */
    cb_perf().last_automation_slot(automation::slot::mod_set_0);
}

/**
 *  The qslivebase::update_bank() function and its overrides do not take care
 *  of changing the performer's playing screenset; the live-frame does that.
 */

void
qsmainwnd::update_bank (int bankid)
{
    if (not_nullptr(m_live_frame))
    {
        int bank { int(m_live_frame->bank_id()) };
        if (bankid != bank)
        {
            automation::slot s
            {
                bankid > bank ?
                    automation::slot::ss_up :
                    automation::slot::ss_dn
            };
            m_live_frame->update_bank(bankid);

            /*
             * Done in the call above:
             *
             * (void) cb_perf().set_playing_screenset(m_live_frame->bank_id());
             */

            std::string name = cb_perf().set_name(bankid);
            QString newname = qt(name);
            ui->txtBankName->setText(newname);
            cb_perf().last_automation_slot(s);
        }
    }
}

/**
 *  Used to grab the std::string bank name and convert it to QString for
 *  display. Let performer set the modify flag, it knows when to do it.
 *  Otherwise, just scrolling to the next screen-set causes a spurious
 *  modification and an annoying prompt to a user exiting the application.
 */

void
qsmainwnd::update_bank_text ()
{
    QString newname = ui->txtBankName->text();
    std::string name = newname.toStdString();
    if (not_nullptr(m_live_frame))
        m_live_frame->update_bank_name(name);

    ui->txtBankName->setText(newname);
}

void
qsmainwnd::show_error_box (const std::string & msgtext)
{
    if (! msgtext.empty())
        qt_error_box(this, msgtext);
}

bool
qsmainwnd::show_error_box_ex (const std::string & msgtext, bool isporterror)
{
    bool result = false;
    if (! msgtext.empty())
    {
        if (not_nullptr(m_msg_error))
            delete m_msg_error;

        m_msg_error = new (std::nothrow) QMessageBox(this);
        if (not_nullptr(m_msg_error))
        {
            QString msg = qt(msgtext);
            QSpacerItem * hspace = new QSpacerItem
            (
                SEQ66_ERROR_BOX_WIDTH, 0,
                QSizePolicy::Minimum, QSizePolicy::Expanding
            );
            QGridLayout * lay = (QGridLayout *) m_msg_error->layout();
            lay->addItem(hspace, lay->rowCount(), 0, 1, lay->columnCount());

            QAbstractButton * yes = nullptr;
            if (isporterror)
            {
                (void) m_msg_error->addButton("OK", QMessageBox::NoRole);
                if (! usr().in_nsm_session())
                {
                    yes = m_msg_error->addButton
                    (
                        "Remap and restart", QMessageBox::YesRole
                    );
                }
                m_msg_error->setIcon(QMessageBox::Question);
            }
            m_msg_error->setText(msg);
            m_msg_error->exec();
            if (isporterror && ! usr().in_nsm_session())
            {
                if (m_msg_error->clickedButton() == yes)
                    result = true;
            }
        }
    }
    return result;
}

/**
 *  This varient is meant to be used in an NSM environment.
 */

bool
qsmainwnd::show_timed_error_box
(
    const std::string & msgtext,
    int timeout
)
{
    if (! msgtext.empty())
    {
        if (not_nullptr(m_msg_error))
            delete m_msg_error;

        m_msg_error = new (std::nothrow) QMessageBox(this);
        if (not_nullptr(m_msg_error))
        {

            /*
             * QTimer::singleShot(timeout, m_msg_error, SLOT(hide));
             */

            QTimer timer;               /* don't use QTimer::singleShot()   */
            timer.setSingleShot(true);
            connect
            (
                &timer, &QTimer::timeout, [&] { m_msg_error->accept(); }
            );
            m_msg_error->setText(qt(msgtext));
            m_msg_error->setStandardButtons(QMessageBox::NoButton);
            timer.start(timeout);
            m_msg_error->exec();        /* m_msg_error->show()  */
        }
    }
    return false;
}

/**
 *  Check for an actual flag change before dirtying the title, which prevents
 *  a lot of flickering. However, it often prevents dirtying the main title.
 */

void
qsmainwnd::enable_save (bool flag)
{
    bool enabled = ui->actionSave->isEnabled();
    if (flag != enabled)
    {
        ui->actionSave->setEnabled(flag);
        m_is_title_dirty = true;
    }
}

void
qsmainwnd::connect_editor_slots ()
{
    connect         // connect to sequence-edit signal from the Live tab
    (
        m_live_frame, SIGNAL(signal_call_editor(int)),
        this, SLOT(load_editor(int))
    );
    connect         // new standalone sequence editor
    (
        m_live_frame, SIGNAL(signal_call_editor_ex(int)),
        this, SLOT(load_qseqedit(int))
    );

    /*
     * Event editor callback.  There is only one, for editing in the tab.
     * The event editor is meant for light use only at this time.
     */

    connect         // connect to sequence-edit signal from the Event tab
    (
        m_live_frame, SIGNAL(signal_call_edit_events(int)),
        this, SLOT(load_event_editor(int))
    );
}

void
qsmainwnd::connect_nsm_slots ()
{
    if (rc().verbose())
    {
        infoprint("Connecting NSM File menu entries");
    }

    /*
     * File / New.  NSM version.
     */

    ui->actionNew->setText("&New MIDI file...");
    ui->actionNew->setToolTip("Clear and set a new MIDI file in session.");
    connect
    (
        ui->actionNew, SIGNAL(triggered(bool)),
        this, SLOT(new_session())
    );

    /*
     * File / Open versus File / Import / Import MIDI into session.
     */

    ui->actionOpen->setVisible(false);
    ui->actionImportMIDIIntoSession->setText("&Import MIDI into session...");
    ui->actionImportMIDIIntoSession->setToolTip
    (
        "Import a MIDI/Seq66 file into the current session."
    );
    ui->menuImport->addAction(ui->actionImportMIDIIntoSession);
    connect
    (
        ui->actionImportMIDIIntoSession, SIGNAL(triggered(bool)),
        this, SLOT(import_midi_into_session())
    );

    /*
     * File / Open Playlist.
     */

    ui->actionOpenPlaylist->setVisible(false);

    /*
     * File / Save session.
     */

    ui->actionSave->setText("&Save session");
    ui->actionSave->setToolTip
    (
        "Save current MIDI file and configuration in the session."
    );
    connect
    (
        ui->actionSave, SIGNAL(triggered(bool)),
        this, SLOT(save_session())
    );

    /*
     * File / Save As...
     */

    ui->actionSave_As->setVisible(false);

    /*
     * File / Export from session
     */

    ui->actionSave_As->setText("&Export from session...");
    ui->actionSave_As->setToolTip("Export as a Seq66 MIDI file.");
    connect
    (
        ui->actionSave_As, SIGNAL(triggered(bool)),
        this, SLOT(save_file_as())
    );

    /*
     * File / Quit ---> File / Hide
     */

    ui->actionQuit->setText("Hide");
    ui->actionClose->setVisible(false); // ui->actionClose->hide();
}

void
qsmainwnd::connect_normal_slots ()
{
    if (rc().verbose())
    {
        infoprint("Connecting normal File menu entries");
    }

    /*
     * File / New.  Connect the GUI elements to event handlers.
     */

    ui->actionNew->setText("&New");
    ui->actionNew->setToolTip("Clear MIDI data to make a new Seq66 tune.");
    connect(ui->actionNew, SIGNAL(triggered(bool)), this, SLOT(new_file()));

    /*
     * File / Open versus File / Import / Import MIDI into session.
     */

    ui->actionImportMIDIIntoSession->setVisible(false);
    ui->actionOpen->setText("&Open...");
    ui->actionOpen->setVisible(true);
    ui->actionOpen->setToolTip("Open a standard or Seq66 MIDI file.");
    connect
    (
        ui->actionOpen, SIGNAL(triggered(bool)),
        this, SLOT(select_and_load_file())
    );

    /*
     * File / Open Playlist.  Also see the Load button in qsessionframe.
     */

    ui->actionOpenPlaylist->setVisible(true);
    connect
    (
        ui->actionOpenPlaylist, SIGNAL(triggered(bool)),
        this, SLOT(show_open_list_dialog())
    );

    /*
     * File / Save
     */

    ui->actionSave->setText("&Save");
    ui->actionSave->setToolTip("Save a Seq66 MIDI file.");
    if (! file_writable(rc().midi_filename()))
        ui->actionSave->setEnabled(false);

    connect(ui->actionSave, SIGNAL(triggered(bool)), this, SLOT(save_file()));

    /*
     * File / Save As...
     */

    ui->actionSave_As->setText("Save &As...");
    ui->actionSave_As->setToolTip("Save as another Seq66 MIDI file.");
    connect
    (
        ui->actionSave_As, SIGNAL(triggered(bool)),
        this, SLOT(save_file_as())
    );

    /*
     * File / Recent MIDI files
     */

    create_action_connections();
    create_action_menu();
    update_recent_files_menu();
}

/**
 *  Opens the Performance Editor (Song Editor).
 *
 *  We will let performer keep track of modifications, and not just set an
 *  is-modified flag just because we opened the song editor.  We're going to
 *  centralize the modification flag in the performer object, and see if it can
 *  work.
 */

void
qsmainwnd::open_performance_edit ()
{
    if (not_nullptr(m_perfedit))
    {
        if (m_perfedit->isVisible())
            m_perfedit->hide();
        else
            m_perfedit->show();
    }
    else
        load_qperfedit(true);
}

/**
 *  Apply full song transposition, if enabled.  Then reset the perfedit
 *  transpose setting to 0.
 */

void
qsmainwnd::apply_song_transpose ()
{
    if (cb_perf().get_transpose() != 0)
    {
        cb_perf().apply_song_transpose();
    }
}

/**
 *  Reload all mute-group settings from the "rc" file.
 */

void
qsmainwnd::reload_mute_groups ()
{
    std::string errmessage;
    bool result = cb_perf().reload_mute_groups(errmessage);
    if (! result)
        show_error_box("Reload of mute-groups failed");
}

/**
 *  Clear all mute-group settings.  Sets all values to false/zero.  Also,
 *  since the intent might be to clean up the MIDI file, the user is prompted
 *  to save.
 *
 *  Should we use clear_mutes() instead?
 */

void
qsmainwnd::clear_mute_groups ()
{
    if (cb_perf().clear_mute_groups())  /* did any mute statuses change?    */
    {
        if (check())
        {
            enable_save();
            if (cb_perf().is_pattern_playing())
                stop();
        }
    }
}

/**
 *  Sets the song-mute mode.
 */

void
qsmainwnd::set_song_mute_on ()
{
    cb_perf().set_song_mute(mutegroups::action::on);
    if (not_nullptr(m_live_frame))
        m_live_frame->refresh();
}

/**
 *  Sets the song-mute mode.
 */

void
qsmainwnd::set_song_mute_off ()
{
    cb_perf().set_song_mute(mutegroups::action::off);
    if (not_nullptr(m_live_frame))
        m_live_frame->refresh();
}

/**
 *  Sets the song-mute mode.
 */

void
qsmainwnd::set_song_mute_toggle ()
{
    cb_perf().set_song_mute(mutegroups::action::toggle);
    cb_perf().last_automation_slot(automation::slot::toggle_mutes);
    if (not_nullptr(m_live_frame))
        m_live_frame->refresh();
}

void
qsmainwnd::set_macros ()
{
    if (not_nullptr(m_rpn_wnd))
    {
        m_rpn_wnd->show();
    }
    else
    {
        m_rpn_wnd = new (std::nothrow) qrpnframe(cb_perf());
        if (not_nullptr(m_rpn_wnd))
            m_rpn_wnd->show();
    }
}

void
qsmainwnd::hide_macros ()
{
    if (not_nullptr(m_rpn_wnd))
        m_rpn_wnd->hide();
}

void
qsmainwnd::set_playscreen_copy ()
{
    bool ok = cb_perf().copy_playscreen();
    ui->actionPasteToCurrentSet->setEnabled(ok);
}

/**
 *  We want to allow multiple pastes of the same screenset. It will also
 *  persist between MIDI files during a run.
 *
 *  if (cb_perf().paste_playscreen(cb_perf().playscreen_number()))
 *      ui->actionPasteToCurrentSet->setEnabled(false);
 */

void
qsmainwnd::set_playscreen_paste ()
{
    (void) cb_perf().paste_to_playscreen();
}

/**
 *  Toggle the group-learn status.  Simply forwards the call to
 *  performer::learn_toggle().
 */

void
qsmainwnd::learn_toggle ()
{
    cb_perf().last_automation_slot(automation::slot::mod_glearn);
    cb_perf().learn_toggle();
    qt_set_icon
    (
        cb_perf().is_group_learn() ? learn2_xpm : learn_xpm, ui->button_learn
    );
}

/**
 *  Implements the Tap button or Tap keystroke (defaults to F9).
 */

void
qsmainwnd::tap ()
{
    midibpm bp = cb_perf().update_tap_bpm();
    update_tap(bp);
}

/**
 *  The set_beats_per_minute() call sets the bpm slot, so
 *  we have to correct that for MIDI Learn.
 */

void
qsmainwnd::update_tap (midibpm bp)
{
    set_tap_button(cb_perf().current_beats());
    if (cb_perf().current_beats() > 1)      /* first one is useless         */
        set_beats_per_minute(bp);           /* ui->spinBpm->setValue(bp)    */

    cb_perf().last_automation_slot(automation::slot::tap_bpm);
}

/**
 *  Sets the label in the Tap button to the given number of taps.
 *
 * \param beats
 *      The current number of times the user has clicked the Tap button/key.
 */

void
qsmainwnd::set_tap_button (int beats)
{
    char temp[8];
    snprintf(temp, sizeof temp, "%d", beats);
    ui->button_tap_bpm->setText(temp);
    enable_save();
}

void
qsmainwnd::set_beats_per_minute (double bp, bool blockchange)
{
    if (blockchange)
        ui->spinBpm->blockSignals(true);

    ui->spinBpm->setValue(bp);
    if (blockchange)
        ui->spinBpm->blockSignals(false);
}

/**
 *  Implements the keep-queue button.
 */

void
qsmainwnd::queue_it ()
{
    bool is_active = ui->button_keep_queue->isChecked();
    cb_perf().set_keep_queue(is_active);
    cb_perf().last_automation_slot(automation::slot::keep_queue);
}

/**
 *  We're adapting this control to make the main GUI as small as possible.
 */

void
qsmainwnd::slot_test ()
{
    /*
     * The code here depends only on what we need to investigate at
     * this time.
     */
}

/**
 *  Clicking on the main Seq66 label (actually a push-button)
 *  closes all open external windows (pattern editor, song editor,
 *  and external live grid. Also performs the hide function of
 *  the perfedit button.
 *
 *  TODO:
 *
 *      The Seq66 hide button does not hide Preferences and
 *      Learn. Hides pattern editor, song editor, NRPN, LFO,
 *      Pattern Fix, and external Live Grid. See
 *      qsmainwnd::remove_everything().
 */

void
qsmainwnd::slot_close_externals()
{
    remove_ex_editors();
    remove_all_live_frames();
    if (not_nullptr(m_perfedit))
    {
        if (m_perfedit->isVisible())
            m_perfedit->hide();
    }

    /*
     * Related to issue #150 NSM issues.
     *
     * ca 2026-12-24. More things to hide. Note that we won't
     * bother trying to hide File and Help dialogs at this time.
     */

    hide_macros();
    hide_midi_learn_frame();
    hide_edit_prefs();
    if (not_nullptr(m_edit_frame))
    {
        m_edit_frame->remove_lfo_frame();
        m_edit_frame->remove_patternfix_frame();
        m_edit_frame->hide_rpn_frame();
    }
}

/**
 *  We're adapting this control to make the main GUI as small as possible.
 */

void
qsmainwnd::slot_show_hide ()
{
    bool hidethem = ui->btnShowHide->isChecked();
    if (hidethem)
    {
        qt_set_icon(show_xpm, ui->btnShowHide);
        ui->menuBar->hide();
        ui->cmb_global_bus->hide();
        ui->cmb_beat_measure->hide();
        ui->cmb_beat_length->hide();
        qt_set_layout_visibility(ui->hLayoutBottom_1, false);
        qt_set_layout_visibility(ui->hLayoutBottom_2, false);
    }
    else
    {
        qt_set_icon(hide_xpm, ui->btnShowHide);
        ui->menuBar->show();
        ui->cmb_global_bus->show();
        ui->cmb_beat_measure->show();
        ui->cmb_beat_length->show();
        qt_set_layout_visibility(ui->hLayoutBottom_1, true);
        qt_set_layout_visibility(ui->hLayoutBottom_2, true);
    }
    cb_perf().last_automation_slot(automation::slot::menu_mode, false);
}

bool
qsmainwnd::export_file_as_smf_0 (const std::string & fname)
{
    bool result = false;
    std::string filename;
    if (fname.empty())
    {
        std::string prompt = "Convert and export file as SMF 0...";
        filename = midi_filename_prompt(prompt, "", true);
    }
    else
        filename = fname;

    if (! filename.empty())
    {
        if (cb_perf().convert_to_smf_0())
        {
            midifile f(filename, choose_ppqn());
            result = f.write(cb_perf(), false);        /* no SeqSpec       */
            if (result)
            {
                rc().session_midi_filename(filename);
                m_is_title_dirty = true;
            }
            else
                show_error_box(f.error_message());
        }
        else
        {
            std::string msg =
                "Could not convert to SMF 0. Verify tracks are active, "
                "in Live mode, and are flattened."
                ;
            show_error_box(msg);
        }
        if (cb_perf().smf_format() != 0)
            ui->smf0Button->hide();
        else
            ui->smf0Button->show();
    }
    return result;
}

/**
 *  Shows a message.  Returns true if the user clicked OK.
 */

bool
qsmainwnd::report_message (const std::string & msg, bool good, bool showcancel)
{
    bool result = false;
    if (! msg.empty())
    {
        if (good)                           /* info message     */
        {
            QMessageBox * mbox = new QMessageBox(this);
            mbox->setText(qt(msg));
            if (showcancel)
            {
                mbox->setInformativeText(tr("Click OK to save, or Cancel"));
                mbox->setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
            }
            else
            {
                mbox->setInformativeText(tr("Action complete"));
                mbox->setStandardButtons(QMessageBox::Ok);
            }

            int choice = mbox->exec();
            result = choice == QMessageBox::Ok;
        }
        else                                /* error message    */
        {
            QErrorMessage * errbox = new QErrorMessage(this);
            errbox->showMessage(qt(msg));
            errbox->exec();
        }
    }
    return result;
}

#if SEQ66_MIDI_LEARN_SUPPORT

/**
 *  To do.
 */

void
qsmainwnd::show_midi_learn_frame (automation::category opcat)
{
    if (is_nullptr(m_midi_learn_frame))
    {
        m_midi_learn_frame = new (std::nothrow) qlearnframe
        (
            cb_perf(), opcat        /* "this" embeds the frame in qsmainwnd */
        );
        m_midi_learn_frame->show();
    }
    else
    {
        delete m_midi_learn_frame;
        m_midi_learn_frame = new (std::nothrow) qlearnframe
        (
            cb_perf(), opcat        /* "this" embeds the frame in qsmainwnd */
        );
        m_midi_learn_frame->show();
    }
}

void
qsmainwnd::hide_midi_learn_frame ()
{
    if (not_nullptr(m_midi_learn_frame))
        m_midi_learn_frame->hide();
}

#endif

bool
qsmainwnd::on_group_learn (bool learning)
{
    qt_set_icon(learning ? learn2_xpm : learn_xpm, ui->button_learn);
    return true;
}

bool
qsmainwnd::on_group_learn_complete (const keystroke & k, bool good)
{
    std::ostringstream os;
    if (good)
    {
        if (usr().enable_learn_confirmation())
        {
            os
                << "MIDI mute-group learn success, mute-group key '" << k.name()
                << "' (code = " << int(k.key())
                << " [0x" << std::hex << std::setw(2) << unsigned(k.key())
                << "]) mapped."
               ;
        }
    }
    else
    {
        os
            << "Key '" << k.name()
            << "' (code = " << int(k.key())
            << " [0x" << std::hex << std::setw(2) << unsigned(k.key())
            << "]) is not a configured mute-group key. "
            << "To add it, edit the 'ctrl' file."
           ;
    }

    bool dirty = good && report_message(os.str(), good, false); /* no Cancel */
    if (dirty)
        m_is_title_dirty = true;

    return good;
}

bool
qsmainwnd::on_automation_change (automation::slot s)
{
    bool result { not_nullptr(m_live_frame) };
    bool slot_used { false };
    if (s == automation::slot::mod_bbt_hms)
    {
        toggle_time_format(true);
        slot_used = true;
    }
    else if (s == automation::slot::loop_LR)
    {
        toggle_loop();
        slot_used = true;
    }
    else if (s == automation::slot::menu_mode)
    {
        bool hide { ! ui->btnShowHide->isChecked() };
        ui->btnShowHide->setChecked(hide);
        slot_show_hide();
        slot_used = true;
    }
    else if
    (
        s == automation::slot::ss_dn || s == automation::slot::ss_up
    )
    {
        /*
         * The big question here is why performer is not notifying for
         * on_set_change(). Here, we get:
         *
         * QObject::killTimer: Timers cannot be stopped from another thread
         * QObject::startTimer: Timers cannot be started from another thread
         *
         * So we just do what on_set_change() purportedly does.
         */

        int setno { cb_perf().playscreen_number() };
        emit signal_set_change(int(setno));
        m_is_title_dirty = true;
        slot_used = true;
    }
    if (slot_used)
        cb_perf().notify_midi_learn(s);

    if (result)
        m_live_frame->set_needs_update();           /* brute force          */

    return result;
}

bool
qsmainwnd::on_sequence_change (seq::number seqno, performer::change ctype)
{
    bool result = not_nullptr(m_live_frame);
    if (result)
    {
        /*
         * Issue #85:  segfault on recording events (not when drawing them).
         *
         *  This code would result in a recreation and the following error a
         *  few times, then a segfault.
         *
         *  QObject::setParent: Cannot set parent, new parent is in a
         *  different thread
         *
         *  Using modification() to fix issue #90 causes flickering as
         *  changes are made that cause performer to notify its clients.
         */

        bool redo = ctype == performer::change::recreate;
        bool domod = cb_perf().modification(ctype);      /* issue #90 */
        m_live_frame->update_sequence(seqno, redo);
        for (auto ip : m_open_live_frames)
            ip.second->update_sequence(seqno, redo);

        update_record_by_status();
        if (domod)
            enable_save(cb_perf().modified());
    }
    return result;
}

bool
qsmainwnd::on_trigger_change (seq::number seqno, performer::change /* mod */)
{
    bool result = not_nullptr(m_live_frame);
    if (result)
    {
        bool save = cb_perf().modified(); /* || mod==performer::change::yes */
        m_live_frame->refresh(seqno);     /* calls on_trigger_change() !    */
        enable_save(save);
        m_is_title_dirty = true;
    }
    return result;
}

bool
qsmainwnd::on_set_change (screenset::number setno, performer::change /*ctype*/)
{
    emit signal_set_change(int(setno));
    m_is_title_dirty = true;
    return true;
}

void
qsmainwnd::update_set_change (int setno)
{
    bool ok = not_nullptr(m_live_frame);
    if (ok)
    {
        if (setno != m_live_frame->bank_id())
        {
            QString bname = qt(cb_perf().set_name(setno));
            m_live_frame->update_bank(setno);       /* updates current bank */
            ui->spinBank->setValue(setno);          /* shows it in spinbox  */
            ui->txtBankName->setText(bname);        /* show set/bank name   */
        }
        else
            m_live_frame->update_bank();            /* updates current bank */

        bool cancopy = cb_perf().playscreen_active_count() > 0;
        ui->actionCopyCurrentSet->setEnabled(cancopy);
        if (not_nullptr(m_song_frame64))
            m_song_frame64->update_sizes();
    }
}

bool
qsmainwnd::on_mutes_change (mutegroup::number group, performer::change mod)
{
    bool result = ! mutegroup::none(group);
    if (result)
    {
        bool ok = mod != performer::change::max;
        if (ok)
        {
            std::string text = cb_perf().group_name(group);
            ui->txtMuteName->setText(qt(text));
        }
    }
    return result;
}

bool
qsmainwnd::on_resolution_change (int ppqn, midibpm bp, performer::change ch)
{
    std::string pstring = std::to_string(ppqn);
    set_ppqn_text(pstring);

    /*
     * if (ch == performer::change::yes)
     *      ui->spinBpm->setValue(bp);
     */

    set_beats_per_minute(bp, ch == performer::change::no);
    m_is_title_dirty = true;
    return true;
}

bool
qsmainwnd::on_song_action (bool signal, playlist::action act)
{
    if (signal)
    {
        int a = playlist::action_to_int(act);
        emit signal_song_action(a);
    }
    else
        m_is_title_dirty = true;

    return true;
}

void
qsmainwnd::update_song_action (int playaction)
{
    bool result = false;
    playlist::action a = playlist::int_to_action(playaction);
    switch (a)
    {
    case playlist::action::next_list:

        result = cb_perf().open_next_list();
        break;

    case playlist::action::next_song:

        result = cb_perf().open_next_song();
        break;

    case playlist::action::previous_song:

        result = cb_perf().open_previous_song();
        break;

    case playlist::action::previous_list:

        result = cb_perf().open_previous_list();
        break;

    default:

        break;
    }
    if (result)
    {
        m_is_title_dirty = true;
        update_window_title(cb_perf().playlist_song_basename());
    }
}

/**
 *  Handles changes to a macro (removed, added, or modified)
 *  by setting the save-ctrl flag.
 */

bool
qsmainwnd::on_macro_change
(
    const std::string & /* macroname */,
    performer::macro operation
)
{
    bool result { operation != performer::macro::sent };
    if (result)
    {
        bool ctrlchange
        {
            operation == performer::macro::removed ||
            operation == performer::macro::added
        };
        if (ctrlchange)
        {
            rc().auto_ctrl_save(true);
        }
        else
        {
            bool seqchange { operation == performer::macro::inserted };
            if (seqchange)
            {
                update_window_title();
                m_is_title_dirty = true;
            }
        }
    }
    return result;
}

/**
 *  This is called when focus changes in the main window.
 */

void
qsmainwnd::changeEvent (QEvent * event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::ActivationChange)
    {
        if (isActiveWindow())
        {
            if (not_nullptr(m_live_frame))
            {
                screenset::number bank = m_live_frame->bank_id();
                screenset::number setno = cb_perf().playscreen_number();
                if (bank != setno)
                    (void) cb_perf().set_playing_screenset(bank);
            }
        }
        else
        {
            // widget is now inactive
        }
    }
}

void
qsmainwnd::resizeEvent (QResizeEvent * /*r*/ )
{
    (void) usr().window_rescale(width(), height());
    recreate_all_slots();
}

bool
qsmainwnd::recreate_all_slots ()
{
    bool result = refresh_captions();
    if (result)
        result = m_live_frame->recreate_all_slots();

    return result;
}

bool
qsmainwnd::refresh_captions ()
{
    bool result = not_nullptr(m_live_frame);
    m_is_title_dirty = false;
    if (result)
    {
        std::string newname;
        if (cb_perf().playlist_active())
            newname = cb_perf().playlist_song();
        else
            newname = rc().midi_filename();

        m_live_frame->set_playlist_name(newname, cb_perf().modified());
    }
    if (cb_perf().playlist_active())
    {
        std::string newname = cb_perf().playlist_song_basename();
        update_window_title(newname);
    }
    return result;
}

void
qsmainwnd::session_manager (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->session_manager(text);
}

void
qsmainwnd::session_path (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->session_path(text);
}

void
qsmainwnd::session_display_name (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->session_display_name(text);
}

void
qsmainwnd::session_client_id (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->session_client_id(text);
}

void
qsmainwnd::session_URL (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->session_URL(text);
}

void
qsmainwnd::session_log_file (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->session_log_file(text);
}

void
qsmainwnd::song_path (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->song_path(text);
}

void
qsmainwnd::last_used_dir (const std::string & text)
{
    if (not_nullptr(m_session_frame))
        m_session_frame->last_used_dir(text);
}

}               // namespace seq66

/*
 * qsmainwnd.cpp
 *
 * vim: sw=4 ts=4 wm=4 et ft=cpp
 */

