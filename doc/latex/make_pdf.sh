#!/bin/sh
#
#******************************************************************************
# make_pdf.sh (meson)
#------------------------------------------------------------------------------
##
# \file       	make_pdf.sh
# \library    	seq66
# \author     	Chris Ahlstrom
# \date       	2026-05-05
# \update     	2026-12-16
# \version    	$Revision$
# \license    	$XPC_SUITE_GPL_LICENSE$
#
#     This file creates the LaTeX documentation in the Meson build
#     directory: build/latex.
#
# openout_any:
#
#     Note that we define the openout_any environment variable so that we can
#     call latex-related programs on files in the build directory, which
#     is outside of the doc/latex tree.
#
# Usage:
#
#     $ cd doc/latex
#     $ ./make_pdf.sh
#
#------------------------------------------------------------------------------

BUILDDIR="../../build"
LATEXDIR="$BUILDDIR/latex"
PDFDIR="seq66/build/latex"
DOCDIR="../../data/share/doc"
PDFMANUALNAME="seq66-user-manual"
PDFLEARNNAME="seq66-akai-mpk-mini-learn"
PDFNSMNAME="seq66-nsm-sessions"
DOMANUAL="yes"
DOLEARN="yes"
DONSM="yes"
COPYTODOCDIR=1
export openout_any="a"

if test "$1" = "--help" ; then

cat << E_O_F

Version: 2026-12-16

Usage: ./make_pdf.sh [ --no-copy ] [ --manual | --learn | --nsm ]

   Run that command from the seq66/doc/latex directory. The warnings are
   found in build/latex-warnings.log. The PDFs are found in
   $LATEXDIR. If --no-copy is not specified, then the PDFs are
   copied to data/share/doc for git check-in.

   The other options cause only one PDF to be created, and --no-copy is
   implied.

   The work.sh --clean command removes everything in
   $BUILDDIR.
E_O_F

   exit 0

else

   if test "$1" = "" ; then
      echo " "
   else
      if test "$1" = "--no-copy" ; then
         echo "Copying to data/share/doc disabled..."
         COPYTODOCDIR=0
      elif test "$1" = "--manual" ; then
         DOLEARN="no"
         DONSM="no"
         COPYTODOCDIR=0
      elif test "$1" = "--learn" ; then
         DOMANUAL="no"
         DONSM="no"
         COPYTODOCDIR=0
      elif test "$1" = "--nsm" ; then
         DOLEARN="no"
         DOMANUAL="no"
         COPYTODOCDIR=0
      else
         echo "Unknown option."
         exit 1
      fi
   fi
   echo "Creating $LATEXDIR..."
   mkdir --verbose --parents $LATEXDIR
   if test $? = 0 ; then
      echo "Running latexmk, output in $LATEXDIR, log in $BUILDDIR..."
      pwd

      if test "$DOMANUAL" = "yes" ; then

      echo "latexmk --aux-directory=$LATEXDIR --output-directory=$LATEXDIR..."
      echo "   --pdf tex/$PDFMANUALNAME > $BUILDDIR/latex-warnings.log"
      latexmk --aux-directory=$LATEXDIR --output-directory=$LATEXDIR -g --silent \
         --pdf tex/$PDFMANUALNAME > $BUILDDIR/latex-warnings.log

      if test $? != 0 ; then
         echo "Error in making the $PDFMANUALNAME PDF, aborting."
         echo "See $PDFDIR/$PDFMANUALNAME.log"
         exit 1
      fi

      fi

      if test "$DOLEARN" = "yes" ; then

      latexmk --aux-directory=$LATEXDIR --output-directory=$LATEXDIR -g \
         --silent --pdf tex/$PDFLEARNNAME >> $BUILDDIR/latex-warnings.log

      if test $? != 0 ; then
         echo "Error in making the $PDFLEARNNAME PDF, aborting."
         echo "See $PDFDIR/$PDFMANUALNAME.log"
         exit 1
      fi

      fi

      if test "$DONSM" = "yes" ; then

      latexmk --aux-directory=$LATEXDIR --output-directory=$LATEXDIR -g \
         --silent --pdf tex/$PDFNSMNAME >> $BUILDDIR/latex-warnings.log

      if test $? != 0 ; then
         echo "Error in making the $PDFNSMNAME PDF, aborting."
         echo "See $PDFDIR/$PDFNSMNAME.log"
         exit 1
      fi

      fi

#     if test $? = 0 ; then
#        echo "Reducing margins"
#        sed -e 's/letterpaper,/letterpaper,margin=2cm,/' \
#           -i $BUILDDIR/latex/refman.tex
#     fi

      if test $? = 0 ; then
         if test $COPYTODOCDIR = 1 ; then
            cp $LATEXDIR/*.pdf $DOCDIR
            if test $? = 0 ; then
               echo "The PDFs are copied to the data/share/doc directory."
            else
               echo "The PDFs copy to data/share/doc failed."
            fi
         fi
      fi
   fi

# Optimize the PDF to cut down on its size.

#  if test -f latex/refman.pdf ; then
#     gs -sDEVICE=pdfwrite -dCompatibilityLevel=1.4 -dNOPAUSE -dQUIET -dBATCH \
#-sOutputFile=../reference_manual.pdf latex/refman.pdf
#  else
#     echo "ERROR: PDF not generated!"
#     exit 1
#  fi

fi

#******************************************************************************
# make_pdf.sh
#------------------------------------------------------------------------------
# vim: ts=3 sw=3 et ft=sh
#------------------------------------------------------------------------------
