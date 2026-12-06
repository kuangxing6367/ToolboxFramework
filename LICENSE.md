# Toolbox Framework License

Version 1.0.1, 2026-12-06

Copyright (C) 2026 Toolbox Framework contributors

## Preamble

This License is a conditional copyright license for the Toolbox Framework (the "Framework"), covering its framework source code, header files, resource scripts, build scripts, and related materials.

The intent of this License is twofold: to permit anyone to freely use the Framework to build, distribute, and commercialize applications of any kind, including proprietary software; and to require that those who modify the Framework's source code and convey the modified version make the modifications available in source form.

Whether an obligation arises depends on a single question: **have you modified the Framework's Covered Software and conveyed the modified version to others?** If you merely use the Framework's interfaces to write your own program without altering any Covered Software, that program is not governed by this License and may use any license, or no license, including fully closed commercial licensing.

This License is an independent instrument. It is not the GNU Affero General Public License version 3, nor a modified or derivative version of it. Its terms are governed solely by this document; the operative boundaries are set out in Sections 5, 6, and 8.

## 1. Definitions

- **"License"** means this document, Toolbox Framework License 1.0.1.
- **"Covered Software"** means the source code and resources of the Framework identified in Section 2, the Executable Form of that source code, and any Modifications thereof, in each case including portions of them.
- **"Source Code Form"** means the form of the work preferred for making modifications.
- **"Executable Form"** means any form of the work other than Source Code Form.
- **"Modification"** means (a) any file in Source Code Form that results from an addition to, deletion from, or modification of the contents of Covered Software; or (b) any new file in Source Code Form that contains Covered Software. Making an exact copy does not constitute a Modification.
- **"Modified Version"** means Covered Software that contains one or more Modifications.
- **"Application"** means a work that combines Covered Software with other material in separate files, where the Covered Software is not Modified. An Application may be an executable program, a library consumer, or any other work that uses the Framework through its interfaces.
- **"Convey"** means to make a copy available to any third party, by any means, including distribution, publication, download, or making the work available over a computer network.
- **"Corresponding Source"** means all source code and resources needed to generate, build, install, and run Covered Software or a Modified Version, and to modify it, including relevant scripts and resource files.
- **"Copyright Holder"** means the copyright owner or owners of the Covered Software.
- **"You"** means any individual or legal entity exercising rights under this License.

## 2. Scope of Covered Software

The Covered Software consists of the files under the following paths in this repository:

- `include/wbui/`
- `src/framework/`
- `res/` (resource scripts, manifest, icons), **excluding** the font files under `res/font/`
- `Makefile`, `build.bat`

The following are **not** Covered Software:

- the font files under `res/font/`, which are licensed separately under the SIL Open Font License 1.1 (see `res/font/OFL.txt`);
- `src/app/` (the sample launcher application);
- `tools/` (sample tool directories);
- `tests/` (test code).

The sample application, sample tools, and test code are also licensed under this License. When You Convey them, You must retain their copyright and license notices, but Sections 4, 5, and 7 do not apply to them. You may replace or remove them freely, and doing so does not trigger the obligations of Section 5.

## 3. License Grants

Subject to the terms of this License, each Copyright Holder grants You a worldwide, royalty-free, non-exclusive license to:

- use, reproduce, build, and make backups of the unmodified Covered Software without condition;
- modify the Covered Software;
- Convey the Covered Software, with or without Modifications;
- use the Covered Software as part of an Application.

There are no restrictions on the field of use or on commercial use.

## 4. Conveying Unmodified Covered Software

You may Convey exact copies of the Covered Software by any medium, provided that You:

- keep all copyright and license notices intact on every copy;
- keep the warranty disclaimer intact;
- include a complete copy of this License with each copy;
- do not remove or alter any notice identified in Section 8.

You may charge for copies, and You may offer paid support or warranties.

## 5. Conveying Modified Versions

If You create a Modified Version and Convey it, You must:

- 5.1 mark the Modified Version prominently as modified, with the date of modification;
- 5.2 license the Modifications under this License, without additional restrictions;
- 5.3 provide the Corresponding Source of the Modified Version, either with it or through a publicly accessible server at no charge;
- 5.4 retain the original copyright, license, and warranty-disclaimer notices;
- 5.5 permit others to further modify and Convey Your Modified Version under terms no less permissive than this License.

You may publish only Your Modifications (for example, as a patch repository or a public fork). You are not required to publish the source of any Application, nor of any code that is not Covered Software.

The obligations in this Section apply only to Covered Software and Modifications. Files of an Application that are not Covered Software are not subject to this Section. In particular, changes limited to `src/app/`, `tools/`, or `tests/` do not trigger these obligations.

## 6. Applications Are Not Covered

If You have not Modified the Covered Software, an Application written with the Framework:

- is not governed by this License; You may license it under any terms, or keep it closed;
- may be closed-source, commercial, and priced independently, with no payment due to the Copyright Holder;
- is not required to adopt this License or to provide corresponding source.

Statically or dynamically linking, including header files, copying header declarations, and calling the Framework's interfaces do not, by themselves, constitute Modifications of Covered Software.

If You both Modify Covered Software and write an Application, the obligations of Section 5 extend only to the Covered Software and Modifications, and not to the Application.

## 7. Network Interaction

If You have Modified the Covered Software and make a Modified Version available for remote interaction over a computer network, You must provide the users of that service with a prominent opportunity to obtain the Corresponding Source of the Modified Version, at no charge.

This Section applies only when You have Modified the Covered Software. Using an unmodified Framework to provide a service does not trigger this Section.

## 8. Notice Retention

When Conveying Covered Software or a Modified Version, You must not remove or obscure:

- the copyright notice of the Framework;
- the name of this License and how to obtain it;
- the notice that the bundled fonts are licensed under the SIL Open Font License 1.1 (see `res/font/OFL.txt`);
- the attribution information listed in the NOTICE file.

This Section does not impose any requirement on Applications. An Application that merely uses the Framework through its interfaces has no obligation to reproduce these notices. Third-party components bundled with the Framework (such as the fonts) remain subject to their own licenses, and their attribution requirements are governed by those licenses.

## 9. Trademarks and Patents

This License does not grant any right to use the Framework's trademarks, service marks, or product names. This License does not grant any patent license, nor does it constitute a commitment to, or a waiver of, any patent right.

## 10. Termination

Your rights under this License terminate automatically if You breach its terms. If You cure the breach within thirty (30) days after receiving written notice from the Copyright Holder, Your rights are reinstated automatically, without prejudice to any action the Copyright Holder has already taken in respect of the breach.

## 11. Disclaimer and Limitation of Liability

The Framework is provided "as is", without warranty of any kind, express or implied, including but not limited to the warranties of merchantability, fitness for a particular purpose, and non-infringement.

To the maximum extent permitted by law, the Copyright Holder is not liable for any damages arising out of or in connection with the Framework or its use, including direct, indirect, incidental, special, or punitive damages.

## 12. Version and Future Versions

The version of this License is 1.0.1. Copyright Holders may publish subsequent versions. You may apply this version or any later version that is explicitly declared compatible.

The font files under `res/font/` are not licensed under this License; their terms are governed by the SIL Open Font License 1.1 (see `res/font/OFL.txt`).

## Exhibit A - Suggested Notice

To identify Covered Software and Modifications, the following notice is recommended at the top of each source file:

    Toolbox Framework
    Copyright (C) 2026 Toolbox Framework contributors
    Licensed under Toolbox Framework License 1.0.1 (see LICENSE.md).
    Modifications: <describe changes and date, if any>

The form of this notice is recommended, not mandatory; the requirements of Sections 4, 5, and 8 govern.
