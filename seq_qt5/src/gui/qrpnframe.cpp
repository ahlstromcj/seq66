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
 * \file          qrpnframe.cpp
 *
 *  This module declares/defines the base class for the (N)RPN/NPRN
 *  window.
 *
 * \library       seq66 application
 * \author        Chris Ahlstrom
 * \date          2026-07-30
 * \updates       2026-12-10
 * \license       GNU GPLv2 or above
 *
 *  The RPN dialog provides a way to enter RPN and NRPN controller events.
 *  It is easier than trying to add them in the event editor.
 */

#include "cfg/settings.hpp"             /* seq66::rc()                      */
#include "midi/controllers.hpp"         /* seq66::string_to_rpn_number()    */
#include "play/clockslist.hpp"          /* seq66::clockslist                */
#include "play/sequence.hpp"            /* seq66::sequence                  */
#include "util/filefunctions.hpp"       /* seq66::filename_base()           */
#include "util/strfunctions.hpp"        /* seq66::expand_byte_vector()      */
#include "qrpnframe.hpp"                /* seq66::qrpnframe                 */
#include "qt5_helpers.hpp"              /* seq66::qt()                      */
#include "ui_qrpnframe.h"

namespace   // anonymous
{
    seq66::sequence s_dummy_pattern;
}

namespace seq66
{

/**
 *  Button numbers for the Select Control radio buttons.
 */

enum rpn_control_t
{
    rpn_control_rpn,
    rpn_control_nrpn,
    rpn_control_data_slider,
    rpn_control_data_incr,
    rpn_control_data_decr,
    rpn_control_other
};

/**
 *  Button numbers for the Select RPN radio buttons.
 */

enum rpn_select_t
{
    rpn_select_pitchbend_range,
    rpn_select_channel_fine_tuning,
    rpn_select_channel_coarse_tuning,
    rpn_select_tuning_program_change,
    rpn_select_tuning_bank_select,
    rpn_select_modulation_depth_range,
    rpn_select_mpe_configuration_message,
    rpn_select_parameter_reset
};

#if defined SEQ66_PLATFORM_DEBUG_TMI

/*
 * For testing only.
 */

rpn::info qrpnframe::sm_rpn_test_info
{
    rpn::control::rpn,
    rpn::parameter::pitchbend_range,
    0,                                  /* time-stamp                       */
    0,                                  /* same as the pitchbend range      */
    1536,                               /* twelve semitones (12 << 7)       */
    "12.0",                             /* the string version of the above  */
    true, true, true
};

#endif

#if defined SEQ66_PLATFORM_DEBUG_TMI

static void
s_show_slot (const std::string & txt)
{
    printf("Slot: %s\n", txt.c_str());
}

#else

static void
s_show_slot (const std::string & txt)
{
    (void) txt;
}

#endif

/**
 *  Tricky constructor. It uses a dummy sequence, which requires a
 *  few handsprings to get right.
 */

qrpnframe::qrpnframe
(
    performer & p,
    QWidget * parent
) :
    qrpnframe (p, s_dummy_pattern, parent)
{
    // See the next constructor for some additional tweaks.
}

/**
 *  Constructor. Some members are initialized in-class.
 *
 *      m_select_control_group  { nullptr }
 *      m_select_value_group    { nullptr }
 *      m_rpn_info              { }
 *      m_rpn_channel           { 0 }
 *      m_time_format           { timeformat::bbt }
 */

qrpnframe::qrpnframe
(
    performer & p,
    sequence & s,
    QWidget * parent
) :
    QFrame                  (parent),
    performer::callbacks    (p),
    ui                      (new Ui::qrpnframe),
    m_perf                  (p),            /* accessor: perf()             */
    m_seq                   (s),            /* accessor: track()            */
    m_midi_timing                           /* used in time calculations    */
    (
        perf().bpm(),
        track().get_beats_per_bar(),
        track().get_beat_width(),
        track().get_ppqn()
    )
{
    ui->setupUi(this);

    /*
     * We have to set this in this constructor, not the one above.
     */

    if (is_nullptr(s.perf()))
    {
        s.set_parent(&p);
        m_null_sequence = true;
    }
    if (not_null_sequence())
    {
        /*
         * Show the pattern number.
         */

        char tmp[24];
        snprintf(tmp, sizeof tmp, "Pattern #%d", track().seq_number());
        ui->label_pattern_no->setText(tmp);
        if (! s.modified())
            ui->label_pattern_modified->hide();
    }
    else
    {
        ui->label_pattern_no->clear();
        ui->label_pattern_modified->hide();
        other_macro_in_force(true);             // ca 2026-09-23
    }
    ui->label_ctrl_modified->hide();

    /*
     * Create a button group to manage the mutual status of the Select
     * RPN buttons. We do this first so that, if "Other" is selected at
     * startup, it won't be changed to "RPN".
     */

    m_select_value_group = new (std::nothrow) QButtonGroup(this);
    if (not_nullptr(m_select_value_group))
    {
        m_select_value_group->addButton
        (
            ui->radio_rpn_pitch_range, rpn_select_pitchbend_range
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_chan_fine_tuning, rpn_select_channel_fine_tuning
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_chan_coarse_tuning, rpn_select_channel_coarse_tuning
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_tune_program_change, rpn_select_tuning_program_change
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_tune_bank_select, rpn_select_tuning_bank_select
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_mod_depth_range, rpn_select_modulation_depth_range
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_mpe_config_msg, rpn_select_mpe_configuration_message
        );
        m_select_value_group->addButton
        (
            ui->radio_rpn_parameter_reset, rpn_select_parameter_reset
        );
        if (not_null_sequence())
            select_rpn_parameter_type(rpn_select_pitchbend_range);
        else
            select_rpn_parameter_type(rpn_select_pitchbend_range);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        auto lambdafunc = [this] (QAbstractButton * abutton)
        {
            slot_select_rpn_parameter_type(m_select_value_group->id(abutton));
        };
        connect
        (
            m_select_value_group,
            &QButtonGroup::buttonClicked, lambdafunc
        );
#else
        connect
        (
            m_select_value_group, SIGNAL(buttonClicked(int)),
            this, SLOT(slot_select_rpn_parameter_type(int))
        );

#endif
    }

    /*
     * Create a button group to manage the mutual status of the Select
     * Control buttons.
     */

    m_select_control_group = new (std::nothrow) QButtonGroup(this);
    if (not_nullptr(m_select_control_group))
    {
        m_select_control_group->addButton
        (
            ui->radio_button_rpn, rpn_control_rpn
        );
        m_select_control_group->addButton
        (
            ui->radio_button_nrpn, rpn_control_nrpn
        );
        m_select_control_group->addButton
        (
            ui->radio_button_rpn_data_slider, rpn_control_data_slider
        );
        m_select_control_group->addButton
        (
            ui->radio_button_rpn_data_incr, rpn_control_data_incr
        );
        m_select_control_group->addButton
        (
            ui->radio_button_rpn_data_decr, rpn_control_data_decr
        );
        m_select_control_group->addButton
        (
            ui->radio_button_other, rpn_control_other
        );
        if (not_null_sequence())
            select_rpn_control(rpn_control_rpn);
        else
            select_rpn_control(rpn_control_other);

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        auto lambdafunc = [this] (QAbstractButton * abutton)
        {
            slot_select_rpn_control(m_select_control_group->id(abutton));
        };
        connect
        (
            m_select_control_group,
            &QButtonGroup::buttonClicked, lambdafunc
        );
#else
        connect
        (
            m_select_control_group, SIGNAL(buttonClicked(int)),
            this, SLOT(slot_select_rpn_control(int))
        );
#endif
    }

    /*
     * Populate the channel combo box, and default to the pattern's
     * current channel selection. The "false" means "do not add a
     * 'Free' entry.
     */

    int ch { int(track().seq_midi_channel()) }; /* track().midi_channel()   */
    int b { int(track().seq_midi_bus()) };
    if (populate_midich_combo(ui->combo_box_channel, b, ch, false))
    {
        /*
         * That function selects the current channel. Now connect the
         * combo-box. Note that this setting does not affect the
         * pattern associated with this dialog; it affects only the
         * data in the (N)RPN-related events created.
         */

        if (is_null_channel(ch))
        {
            ui->combo_box_channel->setCurrentIndex(0);
        }
        connect
        (
            ui->combo_box_channel, SIGNAL(currentIndexChanged(int)),
            this, SLOT(slot_midi_channel(int))
        );
    }

    /*
     * Populate the buss combo box.
     */

    const clockslist & opm = output_port_map();
    mastermidibus * mmb = perf().master_bus();
    ui->combo_box_buss->addItem("Ctrl Out");    /* the default */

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
                ui->combo_box_buss->addItem(qt(busname));
                if (port_unusable(ec))
                    enable_combobox_item(ui->combo_box_buss, b + 1, false);
            }
        }

        /*
         * If midi-control-out is disabled, disable item 0 and select the
         * first active buss item.
         */

        midicontrolout & mco { perf().midi_control_out() };
        bool noctrl { ! mco.is_enabled() };
        if (noctrl)
        {
            enable_combobox_item(ui->combo_box_buss, 0, false);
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
                    if (port_active(ec))
                    {
                        ui->combo_box_buss->setCurrentIndex(b + 1);
                        m_rpn_buss = b;
                        break;
                    }
                }
            }
        }
        else
        {
            ui->combo_box_buss->setCurrentIndex(0);
            m_rpn_buss = null_buss();
        }

        /*
         * Buss combo-box.  If we set a buss, we have to add
         * 1 to it to allow for the "Ctrl Out" entry.
         */

        connect
        (
            ui->combo_box_buss, SIGNAL(currentIndexChanged(int)),
            this, SLOT(slot_midi_buss(int))
        );
    }

    /*
     * The checkboxes in the middle of the frame.
     */

    set_rpn_option_checkboxes ();
    connect
    (
        ui->check_box_rpn_append_data, SIGNAL(stateChanged(int)),
        this, SLOT(slot_rpn_append_data(int))
    );
    connect
    (
        ui->check_box_rpn_append_reset, SIGNAL(stateChanged(int)),
        this, SLOT(slot_rpn_append_reset(int))
    );
    connect
    (
        ui->check_box_rpn_use_fine, SIGNAL(stateChanged(int)),
        this, SLOT(slot_rpn_use_fine_rpn(int))
    );

    /*
     * A line-editor to allow entering arbitrary bytes in order to
     * send data (ok?) or create a macro.
     */
    ui->line_edit_other->clear();
    connect
    (
        ui->line_edit_other, SIGNAL(editingFinished()),
        this, SLOT(slot_macro_other_changed())
    );

    /*
     * Opens a dialog to load a raw MIDI file, such as a SysEx dump.
     * Loading is disabled until "Other" is selected (or the alternate
     * constructor is called), but saving can occur at any time, though useful
     * mainly for SysEx or Meta messages.
     */

    ui->button_load_file->setEnabled(! not_null_sequence());
    connect
    (
        ui->button_load_file, SIGNAL(clicked(bool)),
        this, SLOT(slot_load_file())
    );
    connect
    (
        ui->button_save_file, SIGNAL(clicked(bool)),
        this, SLOT(slot_save_file())
    );

    /*
     * Set the timestamp. The BBT button shows the current time format
     * and changes to the next one when clicked: B:B:T, H:M:S, and ticks.
     */

    if (not_null_sequence())
    {
        set_time_stamp(track().get_tick());
        ui->line_edit_byte_count->setText("0");
    }
    else
        set_time_stamp(0);

    connect
    (
        ui->button_bbt, SIGNAL(clicked(bool)),
        this, SLOT(slot_next_time_format())
    );
    connect
    (
        ui->line_edit_rpn_timestamp, SIGNAL(editingFinished()),
        this, SLOT(slot_timestamp_text_changed())
    );

    /*
     * Show hex status.
     */

    ui->button_hex->setChecked(m_show_in_hex);
    connect
    (
        ui->button_hex, SIGNAL(clicked(bool)),
        this, SLOT(slot_show_in_hex())
    );

    /*
     * Line-edit for the parameter number.
     */

    int tempnumber { int(rpn_info().rpn_parameter_number) };
    set_rpn_parameter_number(true, tempnumber);
    connect
    (
        ui->line_edit_nrpn_param_number, SIGNAL(editingFinished()),
        this, SLOT(slot_param_number_text_changed())
    );

    /*
     * Line-edit for the parameter value. We need the place-holder
     * text to be shown.
     *
     *      int tempvalue { int(rpn_info().rpn_parameter_value) };
     *      set_rpn_parameter_value(tempvalue);
     */

    connect
    (
        ui->line_edit_rpn_param_value, SIGNAL(editingFinished()),
        this, SLOT(slot_param_value_text_changed())
    );

    /*
     * Create Macro button, Macro Name line-edit, and Delete Macro button.
     *
     * ui->line_edit_rpn_macro_name->setText("");
     * ui->line_edit_rpn_macro_name->setPlaceholderText("(name of macro)");
     *
     * We're now going to use an editable combo-box instead.
     */

#if defined USE_LINE_EDIT_RPN_MACRO_NAME
    connect
    (
        ui->line_edit_rpn_macro_name, SIGNAL(editingFinished()),
        this, SLOT(macro_name_changed())        /* not a slot anymore       */
    );
#else
    ui->line_edit_rpn_macro_name->hide();
    populate_macro_combo();                     /* populate & connect slots */
#endif

    connect
    (
        ui->button_rpn_macro, SIGNAL(clicked(bool)),
        this, SLOT(slot_create_macro())
    );
    connect
    (
        ui->button_rpn_delete, SIGNAL(clicked(bool)),
        this, SLOT(slot_delete_macro())
    );

    /*
     * Send (N)RPN/macro button.
     */

    connect
    (
        ui->button_rpn_send, SIGNAL(clicked(bool)),
        this, SLOT(slot_send())
    );

    /*
     * Insert (N)RPN/macro button.
     */

    if (not_null_sequence())
    {
        connect
        (
            ui->button_rpn_insert, SIGNAL(clicked(bool)),
            this, SLOT(slot_insert())
        );
    }

    /*
     * Cancel button
     */

    connect
    (
        ui->button_rpn_cancel, SIGNAL(clicked(bool)),
        this, SLOT(slot_cancel())
    );
}

/**
 *  The destructor.
 */

qrpnframe::~qrpnframe()
{
    delete ui;
}

/**
 *  Truth table for certain GUI elements.
 *
 *  VALUE  | OTHER
 *  EDITED | MACROS || Delete | Create | Insert | Send | Load | Save | Bytes
 *  -------|------------------|--------|--------|------|------|------|------
 *  false  | false  ||   F    |   F    |   F    |  F   |   F  |  F   |  0
 *  false  | true   ||   T    |   T    |   F    |  T   |   T  |  T   | xxxx
 *  true   | false  ||   F    |   T    |   T    |  T   |   F  |  T   | xxxx
 *  true   | true   ||  Err   |  Err   |  Err   | Err  |  Err | Err  |  Err
 */

void
qrpnframe::set_rpn_guis (bool value_edited, bool other)
{
    if (value_edited && other)
    {
        return;
    }
    else
    {
        /*
         * Defaults represent ! value_edited && ! other
         */

        bool del { false };
        bool cre { false };
        bool ins { false };
        bool snd { false };
        bool load { false };
        bool save { false };
        std::string txt { "0" };
        if (other && ! value_edited)
        {
            del = cre = snd = load = save = true;   /* save needs an edit */
        }
        else if (value_edited && ! other)
        {
            cre = ins = snd = save = true;
        }
        if (other != value_edited)
            update_byte_count();
        else
            ui->line_edit_byte_count->setText(qt(txt)); /* "Bytes"          */

        ui->button_rpn_delete->setEnabled(del);     /* "Delete Macro"       */
        ui->button_rpn_macro->setEnabled(cre);      /* "Create/Modify Mac"  */
        ui->button_rpn_insert->setEnabled(ins);     /* "Insert Events"      */
        ui->button_rpn_send->setEnabled(snd);       /* "Send Events"        */
        ui->button_load_file->setEnabled(load);     /* "Load"               */
        ui->button_save_file->setEnabled(save);     /* "Save"               */
    }
}

void
qrpnframe::update_byte_count ()
{
    if (other_macro_in_force())     /* macro_name() is set      */
    {
        midicontrolout & mco { perf().midi_control_out() };
        std::string macnam { macro_name() };
        bool found { mco.find_macro(macnam) };
        if (found)
        {
            const midimacro & mac { mco.macro(macnam) };
            std::string line { mac.line() };    /* name = data  */
            tokenization macpair { tokenize(line, "=") };
            other_macro_tokens(macpair);

            int sz { mac.byte_count() };
            std::string bcs { std::to_string(sz) };
            ui->line_edit_byte_count->setText(qt(bcs));
        }
    }
    else
    {
        rpn r(rpn_info());
        std::string macnam { macro_name() };
        int macchannel { m_rpn_channel };
        tokenization name_and_data
        {
            r.create_rpn_macro_string(macnam, macchannel)
        };
        bool ok { name_and_data.size() == 2 };
        if (ok)
        {
            std::string bcs { std::to_string(r.byte_count()) };
            ui->line_edit_byte_count->setText(qt(bcs));
        }
    }
}

/**
 *  Fills the combo-box for macro names. Similar to qsessionframe ::
 *  populate_macro_combo(), but it does not add the bytes to this narrow
 *  dropdown.
 *
 * \param konnect
 *      If true (the default), connect the slots.
 */

void
qrpnframe::populate_macro_combo (bool konnect)
{
    tokenization names { perf().macro_names() };
    bool macrosactive { perf().macros_active() };
    if (macrosactive)
        macrosactive = ! names.empty();

    if (names.empty())
    {
        /*
         * This should never happen, as Seq66 has a few default
         * macros.
         */
    }
    else
    {
        int counter { 0 };
        int firstenabled { -1 };
        ui->combo_box_macro_name->clear();
#if defined USE_NONE_MACRO_NAME
        ui->combo_box_macro_name->insertItem(counter, "None");
        enable_combobox_item(ui->combo_box_macro_name, counter, true);
        ++counter;
#endif
        for (const auto & name : names)
        {
            if (name.empty())
            {
                break;
            }
            else
            {

                const midibytes & mbytes
                {
                    perf().macro_bytes(name)        /* bytes not used here */
                };
                bool enabled = ! mbytes.empty();
                if (enabled)
                {
                    enabled = name != "header" && name != "footer";
                    if (enabled && firstenabled == (-1))
                        firstenabled = counter;
                }

                QString combotext(qt(name));
                ui->combo_box_macro_name->insertItem(counter, combotext);
                enable_combobox_item
                (
                    ui->combo_box_macro_name, counter, enabled
                );
                ++counter;
            }
        }
        if (counter > 0)
        {
            if (firstenabled != (-1))
            {
                ui->combo_box_macro_name->setCurrentIndex(firstenabled);
                set_macro_name(ui->combo_box_macro_name->currentText());
                if (other_macro_in_force())     /* macro_name() is set      */
                {
                    midicontrolout & mco { perf().midi_control_out() };
                    std::string macnam { macro_name() };
                    bool found { mco.find_macro(macnam) };
                    if (found)
                    {
                        const midimacro & mac { mco.macro(macnam) };
                        std::string line { mac.line() };    /* name = data  */
                        tokenization macpair { tokenize(line, "=") };
                        other_macro_tokens(macpair);

                        int sz { mac.byte_count() };
                        std::string bcs { std::to_string(sz) };
                        ui->line_edit_byte_count->setText(qt(bcs));
                    }
                }
            }
            else
            {
#if defined USE_NONE_MACRO_NAME
                ui->combo_box_macro_name->setCurrentIndex(0);
                macro_name("None");
#else
                macro_name().clear();
#endif
            }
            if (konnect)
            {
                connect
                (
                    ui->combo_box_macro_name, SIGNAL(currentIndexChanged(int)),
                    this, SLOT(slot_pick_macro(int))
                );
                connect
                (
                    ui->combo_box_macro_name->lineEdit(),
                    SIGNAL(editingFinished()),
                    this, SLOT(slot_macro_text())
                );

#if defined USE_ADDITIONAL_COMBO_SLOTS

                /*
                 * Test additions, maybe temporary, ca 2026-08-26
                 */

                connect
                (
                    ui->combo_box_macro_name,
                    SIGNAL(editTextChanged(const QString &)),
                    this, SLOT(slot_macro_text())
                );
                connect
                (
                    ui->combo_box_macro_name,
                    SIGNAL(currentTextChanged(const QString &)),
                    this, SLOT(slot_macro_text())
                );
#endif
            }
        }
    }
}

/**
 *  Help code to deal with macro actions.
 */

void
qrpnframe::notify_macro_change (performer::macro code, bool modified)
{
    if (modified)
    {
        ui->button_rpn_macro->setEnabled(false);
        if (code == performer::macro::inserted)
            ui->label_pattern_modified->show();
        else
            ui->label_ctrl_modified->show();
    }
    else
    {
        ui->button_rpn_macro->setEnabled(true);
        if (code == performer::macro::inserted)
            ui->label_pattern_modified->hide();
        else
            ui->label_ctrl_modified->hide();
    }
    perf().notify_macro_change(macro_name(), code);
}

/**
 *  Selects an RPN control button.
 */

void
qrpnframe::select_rpn_control (int rpncontrol)
{
    bool use_other { false };
    std::string macnam;
    ui->line_edit_other->setEnabled(false);
    switch (rpncontrol)
    {
    case rpn_control_rpn:
        rpn_info().rpn_control_type = rpn::control::rpn;
        ui->radio_button_rpn->setChecked(true);
        macnam = "RPN";
        break;

    case rpn_control_nrpn:
        rpn_info().rpn_control_type = rpn::control::nrpn;
        ui->radio_button_nrpn->setChecked(true);
        set_rpn_parameter_number(false, 0);
        macnam = "NRPN";
        break;

    case rpn_control_data_slider:
        rpn_info().rpn_control_type = rpn::control::slider;
        ui->radio_button_rpn_data_slider->setChecked(true);
        macnam = "Data-slider";
        break;

    case rpn_control_data_incr:
        rpn_info().rpn_control_type = rpn::control::increment;
        ui->radio_button_rpn_data_incr->setChecked(true);
        macnam = "Data-increment";
        break;

    case rpn_control_data_decr:
        rpn_info().rpn_control_type = rpn::control::decrement;
        ui->radio_button_rpn_data_decr->setChecked(true);
        macnam = "Data-decrement";
        break;

    case rpn_control_other:
        rpn_info().rpn_control_type = rpn::control::other;
        ui->radio_button_other->setChecked(true);
        ui->line_edit_other->setEnabled(true);
        ui->button_load_file->setEnabled(true);
        ui->line_edit_rpn_param_value->clear();
        use_other = true;
        break;
    }
    other_macro_in_force(use_other);
    other_macro_tokens().clear();
    if (! macnam.empty())
        set_macro_name(qt(macnam));

    set_plaintext_msg("");
    ui->line_edit_other->clear();
    ui->line_edit_byte_count->setText("0");
    enable_rpn_buttons(! use_other);
    set_rpn_guis(false, use_other);
}

void
qrpnframe::enable_rpn_buttons (bool enable)
{
    ui->check_box_rpn_append_data->setEnabled(enable);
    ui->check_box_rpn_append_reset->setEnabled(enable);
    ui->check_box_rpn_use_fine->setEnabled(enable);
    qt_set_layout_enable(ui->verticalLayoutSelectRPN, enable);
}

void
qrpnframe::select_rpn_parameter_type (int rpnparamtype)
{
    rpn::parameter paramtype { rpn::parameter::rpn_not_active };
    select_rpn_control(rpn_control_rpn);
    switch (rpnparamtype)
    {
    case rpn_select_pitchbend_range:

        paramtype = rpn::parameter::pitchbend_range;
        ui->radio_rpn_pitch_range->setChecked(true);
        break;

    case rpn_select_channel_fine_tuning:

        paramtype = rpn::parameter::channel_fine_tuning;
        ui->radio_rpn_chan_fine_tuning->setChecked(true);
        break;

    case rpn_select_channel_coarse_tuning:

        paramtype = rpn::parameter::channel_coarse_tuning;
        ui->radio_rpn_chan_coarse_tuning->setChecked(true);
        break;

    case rpn_select_tuning_program_change:

        paramtype = rpn::parameter::tuning_program_change;
        ui->radio_rpn_tune_program_change->setChecked(true);
        break;

    case rpn_select_tuning_bank_select:

        paramtype = rpn::parameter::tuning_bank_select;
        ui->radio_rpn_tune_bank_select->setChecked(true);
        break;

    case rpn_select_modulation_depth_range:

        paramtype = rpn::parameter::modulation_depth_range;
        ui->radio_rpn_mod_depth_range->setChecked(true);
        break;

    case rpn_select_mpe_configuration_message:

        paramtype = rpn::parameter::mpe_configuration_msg;
        ui->radio_rpn_mpe_config_msg->setChecked(true);
        break;

    case rpn_select_parameter_reset:

        paramtype = rpn::parameter::parameter_reset;
        ui->radio_rpn_parameter_reset->setChecked(true);
        break;
    }
    rpn_info().rpn_parameter_type = paramtype;
    rpn_info().rpn_parameter_number = rpn::parameter_to_short(paramtype);

    /*
     * Nonsense.
     *
     *  if (not_null_sequence())
     *      select_rpn_control(rpn_control_rpn);
     *  else
     *      select_rpn_control(rpn_control_other);
     */

    midishort pt { rpn_info().rpn_parameter_number };
    set_rpn_parameter_number(true, pt);
}

void
qrpnframe::set_rpn_parameter_number (bool is_rpn, midishort pv)
{
    std::string pvtext { std::to_string(int(pv)) };
    if (m_show_in_hex)
    {
        const char * fmt { pv <= 0xFF ? "0x%02x" : "0x%04x" };
        char tmp[16];
        snprintf(tmp, sizeof tmp, fmt, pv);
        pvtext = tmp;
    }
    ui->line_edit_nrpn_param_number->setText(qt(pvtext));
    ui->line_edit_nrpn_param_number->setReadOnly(is_rpn);
}

void
qrpnframe::set_rpn_parameter_value (midishort pv)
{
    std::string pvtext { std::to_string(int(pv)) };
    if (m_show_in_hex)
    {
        const char * fmt { pv <= 0xFF ? "0x%02x" : "0x%04x" };
        char tmp[16];
        snprintf(tmp, sizeof tmp, fmt, pv);
        pvtext = tmp;
    }
    ui->line_edit_rpn_param_value->setText(qt(pvtext));
    ui->button_rpn_insert->setEnabled(true);
    ui->button_rpn_send->setEnabled(true);
}

void
qrpnframe::slot_select_rpn_control (int r)
{
    select_rpn_control(r);
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_midi_channel (int c)
{
    m_rpn_channel = c;
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_midi_buss (int b)
{
    m_rpn_buss = b == 0 ? null_buss() : b - 1 ;
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::set_rpn_option_checkboxes ()
{
    bool appenddata { rpn_info().rpn_append_data };
    bool appendreset { rpn_info().rpn_append_reset };
    bool usefinerpn { rpn_info().rpn_use_fine_rpn };
    ui->check_box_rpn_append_data->setChecked(appenddata);
    ui->check_box_rpn_append_reset->setChecked(appendreset);
    ui->check_box_rpn_use_fine->setChecked(usefinerpn);
}

void
qrpnframe::slot_rpn_append_data (int state)
{
    bool checked { state == Qt::Checked };
    rpn_info().rpn_append_data = checked;
    set_rpn_option_checkboxes();
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_rpn_append_reset (int state)
{
    bool checked { state == Qt::Checked };
    rpn_info().rpn_append_reset = checked;
    set_rpn_option_checkboxes();
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_rpn_use_fine_rpn (int state)
{
    bool checked { state == Qt::Checked };
    rpn_info().rpn_use_fine_rpn = checked;
    set_rpn_option_checkboxes();
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_select_rpn_parameter_type (int v)
{
    select_rpn_parameter_type(v);
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::set_time_stamp (midipulse ts)
{
    std::string tf;
    rpn_info().rpn_time_stamp = ts;
    switch (m_time_format)
    {
    case timeformat::bbt:

        tf = pulses_to_measurestring(ts, m_midi_timing);
        break;

    case timeformat::hms:

        tf = pulses_to_time_string(ts, m_midi_timing);
        break;

    case timeformat::ticks:

        tf = pulses_to_string(ts);
        break;
    }
    ui->line_edit_rpn_timestamp->setText(qt(tf));
}

/**
 * The user can do these steps in various orders:
 *
 *      -   Select the Other radio button.
 *      -   Select or edit the macro combo-box.
 *      -   Edit the "Other data" field.
 *
 *  We should not enable the "Other data" until Other is checked
 *  and a macro-name is in place.
 *
 *  The text in ui->line_edit_other represents the data in two
 *  human-readable formats:
 *
 *      -   A series of bytes, preferaby in hexadecimal format,
 *          such as "0xF0 ... 0xF7"... if short enough (about 32
 *          bytes). If longer then...
 *      -   A file specification of the form
 *          "file: ~/.config/seq66/roland-empty.syx".
 *          This is normally filled in by the Load button.
 */

void
qrpnframe::slot_macro_other_changed ()
{
#if defined USE_LINE_EDIT_RPN_MACRO_NAME
    QString m { ui->line_edit_rpn_macro_name->text() };
#else
    QString m { ui->combo_box_macro_name->currentText() };
#endif
    QString b { ui->line_edit_other->text() };
    std::string macnam { m.toStdString() };     /* current macro name!  */
    std::string byts { b.toStdString() };
    tokenization macpair;
    if (macnam.empty())
        macnam = "adhoc";

    macpair.push_back(macnam);
    macpair.push_back(byts);
    other_macro_in_force(true);
    other_macro_tokens(macpair);
    set_plaintext_msg(macpair);
    ui->button_rpn_macro->setEnabled(true);
    s_show_slot(__FUNCTION__);
}

/**
 *  Open the file dialog. The button is enabled only if "Other" is
 *  selected.
 *
 *  Note that the test file, data/midi/roland-empty.syx, is
 *  18555 bytes long. The string created from this file's data
 *  could be up to 5 times longer, like 92K bytes.
 *
 *  Writing that to a 'ctrl' file will cause issues, such as a huge
 *  line of data.  One idea is to define a macro line such as the
 *  following:
 *
 *      mt32empty = "file: ~/.config/seq66/roland-empty.sys"
 *
 *  Then load the file only when the data is used.
 */

void
qrpnframe::slot_load_file ()
{
    if (other_macro_in_force())             /* "Other" radio button checked */
    {
        std::string s_filter   /* this may be excessive :-)    */
        {
            "Sysex file (*.syx *.sysex)"
            ";;Raw file (*.raw)"
            ";;Macro file (*.macro *.macros)"
        };
        std::string selectedfile
        {
            show_filespec_select_dialog(this, s_filter)
        };
        bool ok { ! selectedfile.empty() };
        if (ok)
        {
            midicontrolout & mco { perf().midi_control_out() };
            midimacro macdata { mco.read_midi_data(selectedfile) };
            ok = macdata.is_valid();
            if (ok)
            {
                /*
                 * We don't need to save the data, which might be huge,
                 * whether it's a ".syx" file or ".macro" file.
                 *
                 * We save the file specification instead.
                 */

                std::string base    // TODO: ALREADY SET IN read_midi_data()
                {
                    filename_base(selectedfile, true)           /* nix .ext */
                };
                std::string s { "file: " };
                s += selectedfile;  // DITTO
                set_file_name(s);   //set_plaintext_msg(s);
                other_macro_tokens().clear();                   /* be safe  */
                other_macro_tokens().push_back(base);           /* macnam   */
                other_macro_tokens().push_back(s);              /* macfile  */

                /*
                 * Select the "Other" button, which sets up the usage
                 * of "arbitrary macro". Then set the file-name and
                 * the raw data buffer. The "other" vector will
                 * contain the macro-name and the file-name for use
                 * in saving the data.
                 */

                macro_filename(s);

                /*
                 * Load up the "other" line-edit to assure the user.
                 * These function calls are a bit wasteful.
                 * Add a midimacro::macdata.bytes_to_string()?
                 */

                tokenization lines { macdata.bytes_to_lines() };
                std::string longlines { tokenization_to_string(lines) };

                /*
                 * ui->line_edit_other->setText(qt(longlines));
                 */

                std::string bcs { std::to_string(macdata.byte_count()) };
                ui->line_edit_byte_count->setText(qt(bcs));
                ui->button_rpn_insert->setEnabled(true);
                ui->button_rpn_send->setEnabled(true);
                ui->button_save_file->setEnabled(true);
                set_plaintext_msg(longlines);
            }
        }
    }
    s_show_slot(__FUNCTION__);
}

/**
 *  Whenever we need the data from a macro with a value that is
 *  a filename, we need to read the file.
 */

void
qrpnframe::slot_save_file ()
{
    std::string s_filter   /* this may be excessive :-)    */
    {
        "Sysex file (*.syx)"
        ";;Macro file (*.macro)"
    };
    std::string selectedfile { macro_filename() };
    bool useconfigdir { selectedfile.empty() };
    bool ok
    {
        show_file_dialog
        (
            this,
            selectedfile,
            "Save current (N)RPN/Macro data",
            "",                                 /* filter list              */
            true,                               /* we are saving a file     */
            useconfigdir,                       /* normal file, not config  */
            s_filter,                           /* no default extension     */
            true                                /* prompt for overwrite     */
        )
    };
    if (ok)
    {
        midicontrolout & mco { perf().midi_control_out() };
        if (other_macro_in_force())
        {
            midimacro mac(other_macro_tokens());
            std::string macnam { macro_name() };
            midibytes byts { mco.expand_midimacro(mac) };
            int sz { int(byts.size()) };
            std::string bcs { std::to_string(sz) };
            ui->line_edit_byte_count->setText(qt(bcs));
            ok = sz > 0;
            if (ok)
            {
                mac.name(macnam);
                ok = mco.write_midi_data(mac, selectedfile);
            }
        }
        else
        {
            /*
             * TODO: The macro is not yet added to the mco unless we
             * do a create-macro operation. A mco.expand_macro(macnam)
             * is not possible until then. Unless we write a function
             * to use the.....
             */

            rpn r(rpn_info());
            std::string macnam { macro_name() };
            int macchannel { m_rpn_channel };
            tokenization name_and_data
            {
                r.create_rpn_macro_string(macnam, macchannel)
            };
            if (name_and_data.size() < 2)
                return;

            r.name(macnam);

            /*
             * Usually the macro is already expanded, and this
             * call has no effect, unless that macro is not in
             * the 'ctrl' file.
             *
             * (void) mco.expand_macro(macnam);
             */

            (void) mco.expand_midimacro(r);
            ok = mco.write_midi_data(r, selectedfile);
        }
        if (! ok)
            set_plaintext_msg("Error sending macro");
    }
    s_show_slot(__FUNCTION__);
}

/**
 *  Gets to the next time format.
 */

void
qrpnframe::slot_next_time_format ()
{
    m_time_format = next_time_format(m_time_format);

    midipulse ts { rpn_info().rpn_time_stamp };
    std::string tf { time_format_name(m_time_format) };
    ui->button_bbt->setText(qt(tf));
    set_time_stamp(ts);
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_timestamp_text_changed ()
{
    QString t { ui->line_edit_rpn_timestamp->text() };
    std::string ts { t.toStdString() };
    midipulse ticks { string_to_pulses(ts, m_midi_timing, m_time_format) };
    rpn_info().rpn_time_stamp = ticks;
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_param_number_text_changed ()
{
    QString p { ui->line_edit_nrpn_param_number->text() };
    std::string pnumstring { p.toStdString() };
    midishort pnumber { string_to_rpn_number(pnumstring) };
    rpn_info().rpn_parameter_number = pnumber;

    /*
     * If > 6 and not 7F, select NRPN, else select (check) an RPN parameter.
     */

    if (pnumber < 6 || pnumber == 0x7F)
    {
        select_rpn_control(rpn_control_rpn);
        select_rpn_parameter_type(pnumber);
    }
    else
    {
        select_rpn_control(rpn_control_nrpn);
    }
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_param_value_text_changed ()
{
    QString v { ui->line_edit_rpn_param_value->text() };
    std::string valstring { v.toStdString() };
    if (valstring.empty())
    {
        if (other_macro_in_force())
            set_rpn_guis(false, true);
        else
            set_rpn_guis(false, false);
    }
    else
    {
        if (other_macro_in_force())
        {
            // don't change anything
        }
        else
        {
            midishort value { string_to_rpn_number(valstring) };
            rpn_info().rpn_parameter_value = value;

            /*
             * Immediately display the data bytes that would be used.
             */


            bool ok { false };
            rpn r(rpn_info());
            std::string macnam { macro_name() };
            int macchannel { m_rpn_channel };
            tokenization name_and_data
            {
                r.create_rpn_macro_string(macnam, macchannel)
            };
            ok = name_and_data.size() == 2;
            if (ok)
            {
                std::string bcs { std::to_string(r.byte_count()) };
                ui->line_edit_byte_count->setText(qt(bcs));
                set_plaintext_msg(name_and_data);
                set_rpn_guis(true, false);
            }
            else
                set_rpn_guis(false, false);
        }
        s_show_slot(__FUNCTION__);
    }
}

void
qrpnframe::slot_show_in_hex ()
{
    bool isrpn { ui->radio_button_rpn->isChecked() };
    bool checked { ui->button_hex->isChecked() };
    midishort pnumber { rpn_info().rpn_parameter_number };
    m_show_in_hex = checked;
    set_rpn_parameter_number(isrpn, pnumber);
    pnumber = rpn_info().rpn_parameter_value;
    set_rpn_parameter_value(pnumber);
    s_show_slot(__FUNCTION__);
}

/**
 * Handles the interaction between the macro-buttons.
 */

void
qrpnframe::macro_name_changed ()
{
#if defined USE_LINE_EDIT_RPN_MACRO_NAME
    QString m { ui->line_edit_rpn_macro_name->text() };
#else
    QString m { ui->combo_box_macro_name->currentText() };
#endif
    std::string macnam { m.toStdString() };
    bool isempty { macnam.empty() };
    if (isempty)
    {
        /*
         * We want to handle ad hoc macros. An empty name flags
         * this. and an internal, modifiable macro named "adhoc"
         * is assigned when one tabs out of the "other" line-edit.
         *
         * ui->button_rpn_macro->setText("Create Macro");
         */

        ui->button_rpn_macro->setText("Ad Hoc Macro");
        ui->button_rpn_macro->setEnabled(false);
        ui->line_edit_other->clear();
        ui->line_edit_other->setEnabled(true);  // false);
        macro_name("adhoc");                    // .clear();
        other_macro_in_force(true);             // false);
        other_macro_tokens().clear();
    }
    else
    {
        midicontrolout & mco { perf().midi_control_out() };
        bool found { mco.find_macro(macnam) };
        ui->button_rpn_macro->setEnabled(true);
        macro_name(macnam);
        if (found)
        {
            ui->button_rpn_delete->setEnabled(true);
            ui->button_rpn_insert->setEnabled(true);
            ui->button_rpn_send->setEnabled(true);
            ui->button_rpn_macro->setText("Modify Macro");
        }
        else
            ui->button_rpn_macro->setText("Create Macro");

        ui->button_rpn_macro->setEnabled(true);
    }
}

/**
 *  For the next two slots, we first need to create an rpn object with the
 *  current rpn::info data supplied in the constructor in by editing
 *  the various user-interface elements in the qrpnframe.
 *
 *  performer sets this: rc().auto_ctrl_save(true);
 *
 *  TODO: If already present, delete and re-add the macro and
 *        mark it as "modified".
 */

void
qrpnframe::slot_create_macro ()
{
    std::string macnam { macro_name() };        /* selected macro's name    */
    midicontrolout & mco { perf().midi_control_out() };
    bool found { mco.find_macro(macnam) };
    bool ok { false };
    if (other_macro_in_force())
    {
        if (other_macro_tokens().size() < 2)
            return;

        std::string values { other_macro_tokens()[1] };
        other_macro_tokens()[0] = macnam;   /* set the name to be sure  */

        midimacro mac(other_macro_tokens());
        if (found)
        {
            ok = mco.modify_macro(other_macro_tokens());
            if (ok)
                ok = mco.expand_macro(macnam);

            if (ok)
            {
                std::string bcs { std::to_string(mac.byte_count()) };
                ui->line_edit_byte_count->setText(qt(bcs));
                set_plaintext_msg(other_macro_tokens());
                notify_macro_change(performer::macro::modified);
            }
            else
                set_plaintext_msg("Error modifying macro");
        }
        else
        {
            /*
             * See the discussion at midimacros::expand(name).
             */

            ok = mco.add_macro(other_macro_tokens());
            if (ok)
                ok = mco.expand_macro(macnam);

            if (ok)
            {
                std::string bcs { std::to_string(mac.byte_count()) };
                ui->line_edit_byte_count->setText(qt(bcs));
                set_plaintext_msg(values);
                notify_macro_change(performer::macro::added);
            }
            else
                set_plaintext_msg("Error creating macro; duplicate name?");
        }
    }
    else
    {
        int macchannel { m_rpn_channel };
        rpn r { rpn_info() };
        tokenization name_and_data
        {
            r.create_rpn_macro_string(macnam, macchannel)
        };
        if (name_and_data.size() < 2)
            return;

        std::string values { name_and_data[1] };
        if (found)
        {
            ok = mco.modify_macro(name_and_data);
            if (ok)
                ok = mco.expand_macro(macnam);

            if (ok)
            {
                set_plaintext_msg(name_and_data);
                notify_macro_change(performer::macro::modified);
            }
            else
                set_plaintext_msg("Error modifying RPN macro");
        }
        else
        {
            ok = mco.add_macro(name_and_data);
            if (ok)
                ok = mco.expand_macro(macnam);

            if (ok)
            {
                set_plaintext_msg(name_and_data);
                notify_macro_change(performer::macro::added);
            }
            else
            {
                set_plaintext_msg
                (
                    "Error creating RPN macro; duplicate name?"
                );
            }
        }
    }
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::set_macro_name (const QString & name)
{
    std::string macnam { name.toStdString() };
#if defined USE_LINE_EDIT_RPN_MACRO_NAME
    ui->line_edit_rpn_macro_name->setText(name);
#endif
    macro_name(macnam);

    /*
     * This would set the macro name to the name selected in the
     * macro combo-box.
     */

    if (other_macro_in_force())
        macro_name_changed();

    midicontrolout & mco { perf().midi_control_out() };
    bool found { mco.find_macro(macnam) };
    if (found)
    {
        const midimacro & mac { mco.macro(macnam) };
        std::string line { mac.line() };    /* line() gets name and data    */
        std::string bcs { std::to_string(mac.byte_count()) };
        ui->line_edit_byte_count->setText(qt(bcs));
        set_plaintext_msg(line);
        if (other_macro_in_force())         /* macro_name() is set          */
        {
            tokenization macpair { tokenize(line, "=") };
            other_macro_tokens(macpair);
        }
    }
}

/**
 *  An alternate way of getting the text here is
 *
 *      QString name { ui->combo_box_macro_name->itemText(index) };
 */

void
qrpnframe::slot_pick_macro (int index)
{
    (void) index;

    QString name { ui->combo_box_macro_name->currentText() };
    set_macro_name(name);
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_macro_text ()
{
    QString name { ui->combo_box_macro_name->currentText() };
    int counter { ui->combo_box_macro_name->count() };
    int index { ui->combo_box_macro_name->findText(name) };
    bool notfound { index == (-1) };
    if (notfound)
        ui->combo_box_macro_name->insertItem(counter, name);

    set_macro_name(name);
    ui->button_rpn_macro->setEnabled(true);
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::slot_delete_macro ()
{
    std::string macnam { macro_name() };
    int macchannel { m_rpn_channel };
    rpn r { rpn_info() };
    tokenization name_and_data
    {
        r.create_rpn_macro_string(macnam, macchannel)
    };
    bool ok { name_and_data.size() == 2 };
    if (ok)
    {
        midicontrolout & mco { perf().midi_control_out() };
        ok = mco.delete_macro(name_and_data[0]);
        if (ok)
            ok = mco.expand_macros();

        if (ok)
        {
            notify_macro_change(performer::macro::removed);
        }
    }
    if (ok)
    {
        set_plaintext_msg(name_and_data);
        notify_macro_change(performer::macro::added);
    }
    else
        set_plaintext_msg("Error creating macro; duplicate name?");

    s_show_slot(__FUNCTION__);
}

void
qrpnframe::modify_macro ()
{
    std::string macnam { macro_name() };
    int macchannel { m_rpn_channel };
    rpn r { rpn_info() };
    tokenization name_and_data
    {
        r.create_rpn_macro_string(macnam, macchannel)
    };
    bool ok { name_and_data.size() == 2 };
    if (ok)
    {
        midicontrolout & mco { perf().midi_control_out() };
        ok = mco.modify_macro(name_and_data);
        if (ok)
            ok = mco.expand_macros();
    }
    if (ok)
    {
        set_plaintext_msg(name_and_data);
        notify_macro_change(performer::macro::added);
    }
    else
        set_plaintext_msg("Error creating macro; duplicate name?");
}

/**
 *  Send the (N)RPN message or "Other" message out on the MIDI Control Out
 *  buss (by default) or the selected buss.
 */

void
qrpnframe::slot_send ()
{
    bool ok { false };
    bool other { other_macro_in_force() };
    if (other)
    {
        if (macro_filename().empty())
            ok = send_other_macro();
        else
            ok = send_file_macro();
    }
    else
        ok = send_rpn_macro();

    if (ok)
    {
        // TODO ?
    }
    s_show_slot(__FUNCTION__);
}

/**
 *  Compare this function to insert_file_macro(). Getting a file macro is
 *  low overhead. No need to check other_macro_tokens()[1] == file_marker().
 */

bool
qrpnframe::send_file_macro ()
{
    bool result { other_macro_tokens().size() == 2 };
    if (result)
    {
        int macbuss { m_rpn_buss };
        midicontrolout & mco { perf().midi_control_out() };
        midimacro mac(other_macro_tokens());
        if (mac.use_file_storage())
        {
            result = mco.get_midi_data(mac, mac.file_name());
            if (result)
            {
               result = perf().send_macro_bytes(mac, macbuss);
                if (result)
                    notify_macro_change(performer::macro::sent);
            }
        }
        else
            result = false;
    }
    if (! result)
        set_plaintext_msg("Error sending file macro");

    return result;
}

bool
qrpnframe::send_rpn_macro ()
{
    bool result { false };
    rpn r(rpn_info());
    std::string macnam { macro_name() };
    int macchannel { m_rpn_channel };
    int macbuss { m_rpn_buss };
    tokenization name_and_data
    {
        r.create_rpn_macro_string(macnam, macchannel)
    };
    result = name_and_data.size() == 2;
    if (result)
    {
       /*
        * This call uses the macro bytes, not the macro name. If macbuss
        * is null (0xFF), then midicontrolout::send_macro() is called,
        * and it uses it's true_buss() function to call
        * masterbus::play_and_flush(). Otherwise, we need to call
        * true_buss() here.
        */

       result = perf().send_macro_bytes(r, macbuss);
    }
    if (result)
    {
        set_plaintext_msg(name_and_data);
        perf().notify_macro_change(macro_name(), performer::macro::sent);
    }
    else
        set_plaintext_msg("Error sending RPN macro");

    return result;
}

/**
 *  Compare to the "other" side of slot_save_file().
 */

bool
qrpnframe::send_other_macro ()
{
    bool result { other_macro_tokens().size() == 2 };
    if (result)
    {
        midicontrolout & mco { perf().midi_control_out() };
        midimacro mac(other_macro_tokens());
        std::string macnam { macro_name() };
        mac.name(macnam);                   // redundant?

        /*
         * midibytes byts { mco.expand_macro(macnam) };
         */

        midibytes byts { mco.expand_midimacro(mac) };
        int macbuss { m_rpn_buss };
        int sz { int(byts.size()) };
        std::string bcs { std::to_string(sz) };
        ui->line_edit_byte_count->setText(qt(bcs));
        result = sz > 0;
        if (result)
        {
            result = perf().send_macro_bytes(mac, macbuss);
            if (result)
            {
                perf().notify_macro_change
                (
                    macro_name(), performer::macro::sent
                );
            }
        }
    }
    return result;
}

/**
 *  Compare this function to qseqeditframe64::insert_macro(). But we
 *  need to make sure that the vector of events-bytes is made. We also
 *  need to create the macro string for display.
 *
 *  This button is disabled and not connected if running as a
 *  dialog without a real pattern/sequence.
 */

void
qrpnframe::slot_insert ()
{
    bool ok { false };
    bool other { other_macro_in_force() };
    if (other)
    {
        if (macro_filename().empty())
        {
            ok = insert_other_macro();
        }
        else
        {
            ok = insert_file_macro();
        }
    }
    else
        ok = insert_rpn_macro();

    if (ok)
    {
        ui->label_pattern_modified->show();
    }
    else
    {
        // set error string
    }
    s_show_slot(__FUNCTION__);
}

bool
qrpnframe::insert_rpn_macro ()
{
    bool result { false };
    rpn r(rpn_info());
    midipulse tick { rpn_info().rpn_time_stamp };
    std::string macnam { macro_name() };
    int macchannel { m_rpn_channel };
    tokenization name_and_data
    {
        r.create_rpn_macro_string(macnam, macchannel)
    };
    result = name_and_data.size() == 2;
    if (result)
        result = track().add_sequenced_macro(tick, r);

    if (result)
    {
        set_plaintext_msg(name_and_data);
        perf().notify_macro_change(macro_name(), performer::macro::inserted);
    }
    else
        set_plaintext_msg("Error inserting macro");

    return result;
}

bool
qrpnframe::insert_other_macro ()
{
    bool result { other_macro_tokens().size() == 2 };
    if (result)
    {
        std::string macnam { macro_name() };    /* selected macro's name    */
        midimacro mac(other_macro_tokens());    /* has unexpanded tokens    */
        midipulse ts { rpn_info().rpn_time_stamp };
        midicontrolout & mco { perf().midi_control_out() };
        result = mco.find_macro(macnam);
        if (result)
        {
            midibytes byts {  mco.expand_midimacro(mac) };
            result = byts.size() > 0;
            if (result)
               result = track().add_sequenced_macro(ts, mac); /* add_macro()*/
        }
        if (result)
            notify_macro_change(performer::macro::inserted);
        else
            set_plaintext_msg("Error inserting 'other' macro");
    }
    return result;
}

/**
 *  Compare this function to send_file_macro(). Getting a file macro is low
 *  overhead. No need to check other_macro_tokens()[1] == file_marker().
 *  Some code (the check for file usages and getting the midi data) could
 *  be moved to midicontrolout.
 */

bool
qrpnframe::insert_file_macro ()
{
    bool result { other_macro_tokens().size() == 2 };
    if (result)
    {
        midicontrolout & mco { perf().midi_control_out() };
        midipulse ts { rpn_info().rpn_time_stamp };
        midimacro mac(other_macro_tokens());
        if (mac.use_file_storage())
        {
            result = mco.get_midi_data(mac, mac.file_name());
            if (result)
            {
                result = track().add_macro(ts, mac);
                if (result)
                    notify_macro_change(performer::macro::inserted);
            }
        }
        else
            result = false;
    }
    if (! result)
        set_plaintext_msg("Error inserting file macro");

    return result;
}

void
qrpnframe::slot_cancel ()
{
    close();
    s_show_slot(__FUNCTION__);
}

void
qrpnframe::set_plaintext_msg (const std::string & msg)
{
    if (msg == "")
        ui->plain_text_edit_msg->clear();
    else
        ui->plain_text_edit_msg->setPlainText(qt(msg));
}

void
qrpnframe::set_plaintext_msg (const tokenization & tokens)
{
    std::string msg;
    if (tokens.size() == 2)
    {
        msg = tokens[0];
        msg += " = ";
        msg += tokens[1];
    }
    else
    {
        for (const auto & t : tokens)
            msg += t;
    }
    set_plaintext_msg(msg);
}

void
qrpnframe::set_file_name (const std::string & fname)
{
    if (fname == "")
        ui->line_edit_file_name->clear();
    else
        ui->line_edit_file_name->setText(qt(fname));
}

/**
 *  This is a brief list of the performer::macro value:
 *
 *      { removed, added, modified, inserted, sent, loaded, saved }
 *
 *  The qsessionframe currently implements only the removed and sent
 *  operations.
 *
 *  The performer (via its midicontrolout object) is involved in
 *  modified, added, removed, sent, inserted,
 *
 *  The inserted action involves a particular sequence (pattern).
 *
 *  The sent action involves a particular MIDI buss.
 */

bool
qrpnframe::on_macro_change
(
    const std::string & /* macroname */,
    performer::macro operation
)
{
    bool result { operation == performer::macro::removed };
    if (result)
    {
        populate_macro_combo(false);        /* don't (re)connect */
    }
    s_show_slot(__FUNCTION__);
    return result;
}

}               // namespace seq66

/*
 * qrpnframe.cpp
 *
 * vim: sw=4 ts=4 wm=4 et ft=cpp
 */
