#pragma once

#include "CommandBase.hpp"
#include "Thread.hpp"
#include "URI.hpp"
#include "HTTP/MessageHeader/StatusCode.hpp"

#include <set>
#include <map>
#include <atomic>
#include <vector>

namespace HTTP {
namespace Client {
class Response;
class Request;
}
}

class AddElementNotificationClientCommand : public CommandBase
{
public:
    enum class ElementEventType {
        New,
        Changed,
        Deleted,
        Reserved,
        Released,
        Unknown
    };

    struct Client {
        Client(
            const IO::URI::URI& url,
            bool onNew, bool onMod, bool onResChanges, bool onSelChange, bool onWindowChange, bool onProjectEvents, bool onAttrReplacement,
            bool onToolChange, bool onViewEvents, bool onLockableResChanges, bool onToolDefaultChanges,
            bool onAttributeChanges, bool onClassificationChanges, bool onPropertyDefinitionChanges, bool onMarqueeChange, bool on3DSettingsChanges,
            const std::set<API_ElemTypeID>& typesToObserve, const GS::HashSet<API_Guid>& elemsToObserve)
            : url(url), notifyOnNew(onNew), notifyOnModification(onMod), notifyOnReservationChanges(onResChanges), notifyOnSelectionChange(onSelChange),
              notifyOnWindowChange(onWindowChange), notifyOnProjectEvents(onProjectEvents), notifyOnAttributeReplacement(onAttrReplacement),
              notifyOnToolChange(onToolChange), notifyOnViewEvents(onViewEvents), notifyOnLockableReservationChanges(onLockableResChanges),
              notifyOnToolDefaultChanges(onToolDefaultChanges),
              notifyOnAttributeChanges(onAttributeChanges), notifyOnClassificationChanges(onClassificationChanges),
              notifyOnPropertyDefinitionChanges(onPropertyDefinitionChanges), notifyOnMarqueeChange(onMarqueeChange),
              notifyOn3DSettingsChanges(on3DSettingsChanges),
              elementTypesToObserve(typesToObserve), elementsToObserve(elemsToObserve) {}

        IO::URI::URI             url;
        bool                     notifyOnNew;
        bool                     notifyOnModification;
        bool                     notifyOnReservationChanges;
        bool                     notifyOnSelectionChange;
        bool                     notifyOnWindowChange;
        bool                     notifyOnProjectEvents;
        bool                     notifyOnAttributeReplacement;
        bool                     notifyOnToolChange;
        bool                     notifyOnViewEvents;
        bool                     notifyOnLockableReservationChanges;
        bool                     notifyOnToolDefaultChanges;
        // The events of the Archicad 26+ event handlers (ACAPI_Notification_RegisterEventHandler).
        bool                     notifyOnAttributeChanges;
        bool                     notifyOnClassificationChanges;
        bool                     notifyOnPropertyDefinitionChanges;
        bool                     notifyOnMarqueeChange;
        bool                     notifyOn3DSettingsChanges;
        // The element types whose modifications this client is notified of.
        std::set<API_ElemTypeID> elementTypesToObserve;
        // The elements whose modifications this client is notified of, besides the elements of
        // elementTypesToObserve (#2493). With both empty the client observes every element.
        GS::HashSet<API_Guid>    elementsToObserve;
        // Sent as clientId in every message to this client; empty: not sent.
        GS::UniString            clientId;

        bool observesEveryElement () const
        {
            return elementTypesToObserve.empty () && elementsToObserve.IsEmpty ();
        }

        bool acceptsNotificationsForEventType (ElementEventType eventType, const GS::ObjectState& event) const
        {
            if (eventType == ElementEventType::New) {
                return notifyOnNew;
            } else if (eventType == ElementEventType::Changed || eventType == ElementEventType::Deleted) {
                if (!notifyOnModification) {
                    return false;
                }
                if (observesEveryElement ()) {
                    return true;
                }
                // Another client may observe more types or elements; the event of an element
                // this client did not ask for, by its type or in its list, is not sent to it.
                GS::UniString elementTypeName;
                event.Get ("elementType", elementTypeName);
                if (elementTypesToObserve.count (GetElementTypeFromNonLocalizedName (elementTypeName)) > 0) {
                    return true;
                }
                const GS::ObjectState* elementId = event.Get ("elementId");
                return elementId != nullptr && elementsToObserve.Contains (GetGuidFromObjectState (*elementId));
            } else if (eventType == ElementEventType::Reserved || eventType == ElementEventType::Released) {
                return notifyOnReservationChanges;
            }
            return false;
        }

        void Send(HTTP::Client::Request& request, const GS::UniString* body);
    };

public:
    AddElementNotificationClientCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;

    static void UpdateElementObservers ();
    // Whether a new element (or one restored by undo or redo) needs an observer: its type is
    // observed, or it is one of the elements a client listed in elementsToObserve.
    static bool IsObservedElement (const API_Elem_Head& elemHead);
    static void UninstallSelectionChangeHandlerIfNotNeeded ();
    static void SendEventToNotificationClient (ElementEventType eventType, const GS::ObjectState& os);
    static void SendQueuedEventsToNotificationClient ();
    static void SendMessageToNotificationClient (Client& client, const GS::ObjectState& os);
    static GSErrCode ElementEventHandlerProc (const API_NotifyElementType *elemType);
    static bool HasClientToNotifyOnModification ();
    static GS::ObjectState CreateElementEvent (const API_Elem_Head& elemHead);
    static void ReportElementEvents (const std::vector<GS::ObjectState>& changedEvents, const std::vector<GS::ObjectState>& deletedEvents);
    static GSErrCode ElementReservationChangeHandler (const GS::HashTable<API_Guid, short>& reserved,
                                                      const GS::HashSet<API_Guid>&          released,
                                                      const GS::HashSet<API_Guid>&          deleted);
    static GSErrCode SelectionChangeHandler (const API_Neig* selElemNeig);
    static void UninstallAttributeReplacementHandlerIfNotNeeded ();
#ifdef ServerMainVers_2600
    // Archicad 25 has no attribute replacement notification.
    static GSErrCode AttributeReplacementHandler (const API_AttributeReplaceIndexTable& table);
#endif
    static void UninstallToolChangeHandlerIfNotNeeded ();
    static GSErrCode ToolChangeHandler (const API_ToolBoxItem* newToolMode);
    static void UninstallViewEventHandlerIfNotNeeded ();
    static GSErrCode ViewEventHandler (const API_NotifyViewEventType* viewEvent);
    static void UninstallLockableReservationChangeHandlerIfNotNeeded ();
    static GSErrCode LockableReservationChangeHandler (const API_Guid& objectId, short ownerId);
    static void UninstallToolDefaultChangeHandlerIfNotNeeded ();
    static GSErrCode ToolDefaultChangeHandler (const API_ToolBoxItem* defElemType);
    // Registers the Archicad 26+ event handlers (ACAPI_Notification_RegisterEventHandler) the clients
    // need and unregisters the ones no client needs any more.
    static void UpdateEventHandlers ();
    // Sends the message at once to every client whose given notifyOn... option is set.
    static void SendMessageToClients (bool Client::* wantsMessage, const GS::ObjectState& message);
    // Called by the add-on's one project event handler (ProjectEventHandler.cpp) on every project
    // event it catches; sends the window, floor and project events to the clients that asked for them.
    static void ProjectEventHandler (API_NotifyEventID notifID, Int32 param);

private:
    friend class MessageSenderTask;
    friend class RemoveElementNotificationClientCommand;
    static std::map<GS::UniString, Client> clients;
    static bool hasClientToNotifyOnNew;
    static bool hasClientToNotifyOnModification;
    // The elements that have an observer attached while hasClientToNotifyOnModification is
    // set: every element when observesEveryElement is set, otherwise the elements of
    // observedElementTypes and the existing ones of observedElements.
    static bool observesEveryElement;
    static std::set<API_ElemTypeID> observedElementTypes;
    static GS::HashSet<API_Guid> observedElements;
    static bool hasClientToNotifyOnReservationChanges;
    static bool hasClientToNotifyOnSelectionChange;
    static bool hasClientToNotifyOnAttributeReplacement;
    static bool hasClientToNotifyOnToolChange;
    static bool hasClientToNotifyOnViewEvents;
    static bool hasClientToNotifyOnLockableReservationChanges;
    static bool hasClientToNotifyOnToolDefaultChanges;

    using EventQueue = std::map<ElementEventType, std::vector<GS::ObjectState>>;
    static std::unique_ptr<EventQueue> queuedEvents;

    static GS::Thread messageSenderThread;
};

// Reports the elements a Tapir command changed or deleted to the notification clients as
// changedElements and deletedElements (#1825). Archicad does not call the element observers
// of an add-on for the changes that add-on makes itself, so without this the clients never
// hear of Tapir's own changes. Create it before the command changes anything, with every
// element the command may change or delete, and call Report after its undoable command.
// An element is reported as deleted when it no longer exists, and as changed when its
// modification stamp changed or the command marked it with MarkChanged (a property value
// change, for example, may leave the stamp as it was). Does nothing without a client that
// wants modification notifications.
class ElementChangeReporter
{
public:
    ElementChangeReporter ();
    explicit ElementChangeReporter (const GS::Array<API_Guid>& elementsToWatch);

    void Add (const API_Guid& element);
    // Adds the "elementId" of each item (the items of a Modify<Tool> command); items without one are skipped.
    void AddElementIdsOf (const GS::Array<GS::ObjectState>& items);
    void MarkChanged (const API_Guid& element);
    // Marks the "elementId" of item as changed when executionResult is a successful execution result.
    void MarkChangedIfSucceeded (const GS::ObjectState& item, const GS::ObjectState& executionResult);
    void Report () const;

private:
    bool                                    enabled;
    GS::Array<API_Guid>                     elements;
    GS::HashTable<API_Guid, API_Elem_Head>  headersBefore;
    GS::HashSet<API_Guid>                   markedChanged;
};

class RemoveElementNotificationClientCommand : public CommandBase
{
public:
    RemoveElementNotificationClientCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
