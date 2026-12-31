.. include:: ../exports/alias.include

.. _pro_type_registration:

Type Registration |Pro|
========================

Every method described in :ref:`statistics_backend` that needs a topic's data type (spying, charting, dynamic
type inspection) relies on that type having been *discovered* on the network: a remote participant must have
propagated its type information over DDS before the backend can use it. *Type Registration* removes that
requirement by letting an application supply a type definition directly. The type can then be used for topics
whose publisher has not started yet, or whose type is never advertised over DDS (for example a *Safe DDS*
topic).

By default, a registered type is available in every domain: it is added to every active monitor and to any monitor
created afterwards. It can also be registered :ref:`only for some domains <pro_type_registration_scope>`. It is
resolvable by name from the same spy, publisher, topic-chart and topic-type-schema flows
described in :ref:`pro_topic_data_interaction`, for a topic name of the caller's choosing. Discovery
never replaces a registered definition. Registration is session-only: registered types are not persisted across a process restart, and must be registered again if
needed.

Registering from IDL
---------------------

|register_type-api| parses a type from its IDL definition:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-REGISTER-TYPE-EXAMPLE
    :end-before: //!
    :dedent: 8

The type is parsed into a ``DynamicType`` and registered under ``type_name``. The ``type_name`` given does not
need to match a struct defined in the IDL: when it differs from an explicitly given ``struct_name``, the built
struct is wrapped in an XTypes alias named ``type_name``, since DDS/XTypes allows registering a ``TypeSupport``
under any type name independently of the type's own internal name. When ``struct_name`` is left empty (the
default), ``type_name`` must name a struct in the IDL, and a bare name is resolved to its fully qualified form
(for example ``Log`` to ``rcl_interfaces::msg::Log``). The type is then registered under that fully qualified
struct name, with no alias involved.

The IDL may reference auxiliary files through ``#include`` directives; pass their contents via the optional
``aux_files`` map, keyed by the relative filename used in the ``#include`` (for example
``"common/Header.idl"``), so the includes resolve while parsing.

On failure, |register_type-api| returns a status code below and leaves ``error_message`` filled in with a
human-readable description; nothing already registered is modified.

.. list-table::
    :header-rows: 1

    * - |RegisterTypeStatus-api| value
      - Meaning
    * - ``OK``
      - The type was parsed and registered successfully.
    * - ``INVALID_INPUT``
      - The type name or the IDL was empty.
    * - ``PARSE_ERROR``
      - The IDL could not be parsed.
    * - ``TYPE_NAME_NOT_IN_IDL``
      - The struct to build (``struct_name``, or ``type_name`` when ``struct_name`` is empty) does not appear in
        the IDL.
    * - ``ALREADY_EXISTS``
      - A type with the given name is already known, either discovered or previously registered.
    * - ``RELEASE_FAILED``
      - Only with ``replace_existing`` (see :ref:`pro_type_registration_scope`): a monitor could not release the
        definition it had. Every definition was kept.
    * - ``BUSY``
      - A :ref:`directory of IDL files <pro_type_registration_directory>` was being loaded. Nothing was registered: try
        again when it has finished.

Registering from a serialized TypeObject
------------------------------------------

|register_type_from_type_object-api| does the same without going through the IDL text parser. The given XTypes
``CompleteTypeObject``, serialized as an XCDRv2 byte string, is deserialized and a ``DynamicType`` is built
directly from it, the same path live discovery uses to build a type. This is required for types the IDL grammar
parser cannot yet handle, such as ``bitset`` or ``bitmask`` members: those build correctly from a ``TypeObject``
but fail to re-parse from their own serialized IDL. Replaying an offline recording also uses this path, since
every recorded type already carries its own ``TypeObject``.

.. important::

   Any dependency ``TypeObject`` referenced by the one being registered must already be registered in the
   ``DomainParticipantFactory``'s type object registry. Offline recording playback registers every recorded type
   before building any of them, for exactly this reason.

.. _pro_type_registration_scope:

Registering for some domains
----------------------------

The overloads of |register_type-api| and |register_type_from_type_object-api| that take a |TypeRegistration-api| can
limit the registration to some domains, so the same type name can have a different definition in each one:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-REGISTER-TYPE-SCOPE-EXAMPLE
    :end-before: //!
    :dedent: 8

Domains are given by name in a |TypeScope-api|. For a domain monitored by number, the name is that number (``"0"``). A
domain does not need to be monitored when the type is registered. The default scope is every domain, now and in the
future, except those listed in ``excluded_domains``.

If one of the domains already has another definition of the name, the registration is refused with ``ALREADY_EXISTS``. Set
``replace_existing`` to replace it. The spies and publishers that use the old definition are stopped first, and
``released`` lists them so the application can start them again.

The |TypeRegistrationResult-api| also says in which domains the registration completed a type known only by its name
(``completed_domains``), matched the definition already discovered (``adopted_domains``), or replaced another one
(``replaced_domains``).

.. _pro_type_registration_directory:

Registering a directory of IDL files
------------------------------------

|register_idl_directory-api| registers every structure declared in a set of IDL files. ``#include`` directives are
searched for in the directory:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-REGISTER-IDL-DIRECTORY-EXAMPLE
    :end-before: //!
    :dedent: 8

A problem in one file or structure does not prevent the others from being registered. A file that cannot be parsed, or
that declares again a type with a different definition, is skipped whole. Unions, enumerations, bitmasks, bitsets and
aliases are only registered as part of the structures that use them.

The |IdlDirectoryReport-api| lists every file, and every structure with its result:

.. list-table::
    :header-rows: 1

    * - |IdlDirectoryTypeStatus-api| value
      - Meaning
    * - ``REGISTERED``
      - The structure was registered.
    * - ``ALREADY_REGISTERED``
      - The same definition was already known.
    * - ``NAME_CONFLICT``
      - Another definition with the same name is already known. It was not replaced.
    * - ``DEPENDENCY_CONFLICT``
      - The structure uses a type that is already known with another definition.
    * - ``FAILED``
      - The structure could not be registered or loaded. ``message`` says why.

Optional parameters:

* ``type_names`` registers only the structures with these names.
* ``progress`` is a callback that receives the number of files loaded and the total. Return ``false`` to stop: nothing is
  registered. It must not call the backend.
* Another overload takes a |TypeScope-api|, to register the structures only for some domains.

.. _pro_type_unregistration:

Unregistering a type
--------------------

|unregister_type-api| removes the definition of a type, either registered or discovered, from every domain or from those
of a |TypeScope-api|:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-UNREGISTER-TYPE-EXAMPLE
    :end-before: //!
    :dedent: 8

The spies and publishers that use the type are stopped first. Its topics stay linked to the type name and can be used
again when it has a new definition. If the type was registered and the endpoints of the domain announce their own
definition, that one is used at once.

The definition is removed from all the requested domains or from none of them. If a monitor cannot release the type, the
result is ``FAILED`` and every definition is kept. The other values of |UnregisterTypeStatus-api| are ``OK``,
``INVALID_INPUT``, ``NOT_KNOWN`` (no requested domain has a definition) and ``NOT_ALLOWED`` (a built-in type of the
monitor).

Inspecting registered types
------------------------------

* |get_registered_type_names-api| returns the Topic Type Names of every type registered via
  |register_type-api| or |register_type_from_type_object-api|. Discovered types are not included, so a caller
  can offer the user-registered ones as a distinct list (for example, in a type-registration form).
* |get_registered_type_struct_name-api| returns the underlying struct name of a registered type: for a type
  registered under an alias this is the aliased struct's name, otherwise it is the same name. This lets a
  caller that persists a registered type (for example, a saved workspace) later re-register it with the correct
  ``struct_name`` so the alias is rebuilt identically.
* |get_all_type_idls-api| returns every known type that has a stored IDL, whether discovered or registered, as
  a map of type name to IDL text. A caller can use it to offer existing types as a starting point when
  registering a new one.

These functions describe the types known in each domain, both registered and discovered:

* |get_known_types-api| returns every known type as a |KnownType-api|, with one |TypeOnDomain-api| for each domain. It
  contains the state of the definition (``REGISTERED``, ``DISCOVERED`` or ``NAME_ONLY``), who registered it, the topics
  that use it, its active spies and publishers, and its conflicts. |get_known_type-api| returns a single type.
* |get_known_type_idl-api| returns the IDL of a type in a given domain, with ROS 2 names demangled or as they are on the
  network.
* |get_topic_type_state-api| returns what a monitor knows of the type of one of its topics.
* |get_types_generation-api| returns a number that changes whenever any of this information does. It is cheap to call, so
  an application can poll it to know when to refresh.

.. _pro_type_conflicts:

Data type conflicts
-------------------

A *data type conflict* exists when a domain uses one definition of a type name and there is another, different one.
The other definition can be announced by an endpoint of the domain, or be stored in a loaded recording. Samples written
with it may not be decoded correctly.

|get_type_definition_conflicts-api| returns the current conflicts. Each |TypeDefinitionConflict-api| contains both
definitions and the topics where the other one is announced:

.. literalinclude:: /code/StatisticsBackendProTests.cpp
    :language: c++
    :start-after: //CONF-PRO-TYPE-CONFLICTS-EXAMPLE
    :end-before: //!
    :dedent: 8

There are two ways to settle a conflict:

* **Keep the definition in use**, with |dismiss_type_definition_conflict-api|. The conflict is listed again only if
  another definition is announced or put in use.
* **Use the other definition**, by registering it with ``replace_existing`` and ``settle_conflicts``. Set also
  ``definition_id`` and ``definition_domain`` to those of the conflict, so the definition is registered exactly as it was
  announced. The one parsed from the IDL may lose details such as member identifiers.

|get_kept_type_definition_conflicts-api| returns the conflicts that were dismissed, and
|keep_type_definition_conflicts-api| restores them in another session.
|get_topics_of_other_recorded_definitions-api| returns the topics of a recording that use a definition of the type other
than the one in use.

The built-in alert rule *Data type conflict* raises an alert for each one (see :ref:`pro_alerts`).
