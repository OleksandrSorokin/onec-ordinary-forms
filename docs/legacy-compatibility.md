# Legacy ordinary-form compatibility (test branch)

This branch adds narrowly verified storage layouts. It is not a replacement for
native Designer validation, and unsupported properties continue to fail strict
conversion instead of being silently discarded.

## Named XML changes

- A legacy absolute Windows font can contain a negative logical character
  height. Keep it as `logicalHeight="-13"`, not a negative point-size
  `height="-1.3"`. The fields are mutually exclusive. The verified version-6/7
  absolute font layouts retain the sign, explicit flags, charset and scale.
- The standard command named `Pick` uses storage ID 422 in the default command
  namespace. It is distinct from `Select` (95). The source and placement context
  remain named fields; the number is not emitted as an arbitrary command.
- The whole-column merge storage variant with a missing first row and a stored
  last-row extent can retain the latter as `lastRow` while leaving `firstRow`
  absent. It is not a rectangle. This exception is limited to the observed
  whole-column merge record; unrelated partial ranges remain invalid.
- String+Number spreadsheet cell domains, when supported, require a named
  explicit `String` or `Number` value and an InputField with the verified domain.
  The type qualifiers and order are preserved separately from the stored value;
  omitting an ambiguous compound value is not supported.
- An old empty drawing catalogue can retain positive named-drawing identifiers
  even when it has no drawing or note objects and no assigned-ID watermark.
  Represent such a saved registry entry explicitly as
  `<NamedDrawing name="FuturePicture" drawingId="7" unresolved="true"/>`.
  This preserves the name and identifier without inventing a drawing or
  allowing a dangling reference in a populated catalogue. Unresolved markers
  in other contexts, or with a zero identifier, remain invalid.

- A legacy library-kind picture descriptor can contain the zero numeric
  identity with empty names, default transparency coordinates, transparency
  enabled and no fragment. It is preserved as
  `<Picture transparent="true" emptyLibraryIdentity="true"/>` (or the named
  picture property for that owner). It is not an asset or a kind-zero absent
  picture. Other null-library flags, missing or unknown nonzero identities,
  or mixed targets continue to fail strict validation.

## Native test witness

On platform 8.3.20.1549, an independently authored synthetic ordinary form with
a label using `logicalHeight="-13"` and a command-bar button using
`<StandardAction command="Pick" context="Form" source="AllSources"/>`
was built to Form.bin, compiled into an external data processor by Designer,
and exported again. Both native commands returned exit code 0. Strict dumping
of the native readback preserved every attribute of the font and standard
action. A subsequent build and strict redump produced identical named XML and
sidecars. This verifies the storage acceptance and independent reconstruction;
it does not imply that a particular configuration's command-click behavior
was tested.

A second synthetic ordinary form contained a whole-column merge with
`firstColumn="2" lastRow="7" lastColumn="4"` and two String+Number
InputField cells containing an explicitly typed Number and String. Native
Designer on 8.3.20.1549 compiled and re-exported it successfully. All merge
coordinates, both type domains/qualifiers, both explicit values and their
editor properties remained semantically identical. Designer inserted its
standard page and language settings; the strict readback retained those
too. An independent named build/redump of that readback was byte-identical.

A third synthetic form contained a named drawing registry entry with an
unresolved positive drawing ID and an empty catalogue. Designer 8.3.20.1549
compiled and re-exported it successfully. The original name, ID, and explicit
unresolved state were retained on strict readback; independent named build
and strict redump were identical. No drawing object was fabricated.

A fourth synthetic form had one default picture descriptor changed to the
observed library-kind zero numeric identity. Designer 8.3.20.1549 retained
the exact kind-one descriptor on successful external build and export.
Strict readback exposed its named `TitlePicture` marker, and independent
build/redump preserved the same named package and native descriptor.
Unknown or malformed picture identities remain rejected.

A source fixture can be recreated using the above named attributes and a
minimal synthetic ordinary external data processor, without real configuration
or customer data. The test suite includes positive independent rebuilds and
negative malformed or unrelated layouts. Windows CI additionally runs a small
native filesystem root/identity probe before dependency compilation, and
checks long Unicode paths and nested-output/hard-link guards.

## Verification boundary

Successful synthetic tests are not proof that every old configuration form
can be converted. Check each targeted configuration using strict directory
`dump`, then `build` and strict `dump` again if the full tree is convertible.
Compare the named source and sidecars, and validate representative externally
compiled forms in the actual supported platform. Do not substitute draft
output for a successful strict conversion.
