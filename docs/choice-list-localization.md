# ChoiceList localization

This small fork is based on upstream v1.0.0-rc.7, commit
`4d83d769904047a125bf80d5e7ffc652041fb100`.

## Problem

In a native ordinary-form ChoiceList, the machine column identifiers Value
and Presentation and their type patterns remain fixed, but the display
captions depend on the platform language. Requiring the Russian display
captions for every native list rejects localized forms with OOF1114.

## Representation

The fork keeps both display captions in the model and optionally in
the named XML as valueColumnCaption and presentationColumnCaption.
The native column identifiers, ordering, type-pattern GUID, widths and row
contents remain strictly validated. Existing Russian defaults are omitted
from XML to preserve compatibility with upstream source packages.

Example (empty ChoiceList):

    <ChoiceList valueColumnCaption="Значення" presentationColumnCaption="Представлення"/>

Do not replace the actual locale by guessing a language. Preserve the
original captions, including intentional empty values. A consumer that does
not support the new attributes cannot safely build those localized packages.

## Validation

The public tests use only synthetic data: native-shaped records with
Ukrainian, English, default Russian, empty and XML-escaped captions;
an embedded table ChoiceField; malformed structural columns; and exact
stream and XML round-trip. The Windows candidate workflow compiles and
runs the complete test suite, then packages the executable with checksums.

Until a native Designer round-trip confirms each intended 1C/BAS platform,
treat the executable as experimental and use only copies of source files.
Do not use --draft output for loading into a configuration. No private
configuration sources or test data are included in this repository.
