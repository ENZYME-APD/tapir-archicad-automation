#include "MEPCommands.hpp"
#include "NotificationCommands.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <vector>

#ifdef ServerMainVers_2800
#include "ACAPI/Result.hpp"
#include "ACAPI/MEPAdapter.hpp"
#include "ACAPI/MEPTypes.hpp"
#include "ACAPI/MEPEnums.hpp"
#include "ACAPI/MEPElement.hpp"
#include "ACAPI/MEPPort.hpp"
#include "ACAPI/MEPPipingPort.hpp"
#include "ACAPI/MEPVentilationPort.hpp"
#include "ACAPI/MEPRoutingElement.hpp"
#include "ACAPI/MEPRoutingElementDefault.hpp"
#include "ACAPI/MEPRoutingSegment.hpp"
#include "ACAPI/MEPRoutingSegmentDefault.hpp"
#include "ACAPI/MEPRoutingNode.hpp"
#include "ACAPI/MEPRigidSegmentDefault.hpp"
#include "ACAPI/MEPRoutingNodeDefault.hpp"
#include "ACAPI/MEPRigidSegment.hpp"
#include "ACAPI/MEPTransitionDefault.hpp"
#ifdef ServerMainVers_2900
#include "ACAPI/MEPElbowDefault.hpp"
#else
#include "ACAPI/MEPBendDefault.hpp"
#endif
#include "ACAPI/MEPTerminalDefault.hpp"
#include "ACAPI/MEPAccessoryDefault.hpp"
#include "ACAPI/MEPEquipmentDefault.hpp"
#include "ACAPI/MEPFittingDefault.hpp"
#include "ACAPI/MEPDistributionSystemsGraph.hpp"
#include "ACAPI/MEPDistributionSystem.hpp"
#include "ACAPI/MEPDistributionSystemsGraphTreeNode.hpp"
#include "ACAPI/MEPPipeSegmentPreferenceTable.hpp"
#include "ACAPI/MEPPipeSegmentPreferenceTableContainer.hpp"
#include "ACAPI/MEPDuctCircularSegmentPreferenceTable.hpp"
#include "ACAPI/MEPDuctSegmentPreferenceTableContainer.hpp"
#include "ACAPI/MEPDuctRectangularSegmentPreferenceTable.hpp"
#include "ACAPI/MEPCableCarrierSegmentPreferenceTable.hpp"
#include "ACAPI/MEPCableCarrierSegmentPreferenceTableContainer.hpp"
#include "ACAPI/MEPPipeElbowPreferenceTable.hpp"
#include "ACAPI/MEPPipeElbowPreferenceTableContainer.hpp"
#include "ACAPI/MEPPipeBranchPreferenceTable.hpp"
#include "ACAPI/MEPPipeBranchPreferenceTableContainer.hpp"
#include "ACAPI/MEPDuctElbowPreferenceTable.hpp"
#include "ACAPI/MEPDuctElbowPreferenceTableContainer.hpp"
#include "ACAPI/MEPDuctBranchPreferenceTable.hpp"
#include "ACAPI/MEPDuctBranchPreferenceTableContainer.hpp"
#include "ACAPI/MEPPipeReferenceSet.hpp"
#include "ACAPI/MEPDuctReferenceSet.hpp"
#include "ACAPI/MEPRoutingNodeDefault.hpp"
#include "ACAPI/MEPTransitionDefault.hpp"
#include "ACAPI/MEPFlexibleSegmentDefault.hpp"
#include "ACAPI/MEPPortDefaultBase.hpp"
#include "ACAPI/MEPPipingPortDefault.hpp"
#include "ACAPI/MEPVentilationPortDefault.hpp"
#include "ACAPI/MEPCableCarrierPortDefault.hpp"
#include "ACAPI/MEPTerminal.hpp"
#include "ACAPI/MEPAccessory.hpp"
#include "ACAPI/MEPEquipment.hpp"
#include "ACAPI/MEPFitting.hpp"
#include "ACAPI/MEPRigidSegment.hpp"
#include "ACAPI/MEPFlexibleSegment.hpp"
#include "ACAPI/MEPBranch.hpp"
#include "ACAPI/MEPBranchDefault.hpp"
#include "ACAPI/MEPTakeOff.hpp"
#include "ACAPI/MEPTakeOffDefault.hpp"
#include "ACAPI/MEPTransition.hpp"
#include "ACAPI/MEPCableCarrierPort.hpp"
#include "ACAPI/MEPModifiableElement.hpp"
#ifdef ServerMainVers_2900
#include "ACAPI/MEPElbowDefault.hpp"
#include "ACAPI/MEPElbow.hpp"
#include "ACAPI/MEPPipeTransitionPreferenceTable.hpp"
#include "ACAPI/MEPPipeTransitionPreferenceTableContainer.hpp"
#include "ACAPI/MEPDuctTransitionPreferenceTable.hpp"
#include "ACAPI/MEPDuctTransitionPreferenceTableContainer.hpp"
#include "ACAPI/MEPPipeAngleSet.hpp"
#include "ACAPI/MEPDuctAngleSet.hpp"
#include "ACAPI/MEPSystemGroup.hpp"
#include "ACAPI/MEPPhysicalSystem.hpp"
#endif

#include <optional>
#include <utility>
#include <type_traits>
#include <variant>

using namespace ACAPI::MEP;
#elif defined (ServerMainVers_2700)
// Archicad 27 runs ConnectMEPElements, CheckMEPPortConnectability, GetMEPPorts, GetMEPToolDefaults and
// ModifyMEPElements with the MEP API of Archicad 27.
#include "ACAPI/Result.hpp"
#include "ACAPI/MEPAdapter.hpp"
#include "ACAPI/MEPEnums.hpp"
#include "ACAPI/MEPTypes.hpp"
#include "ACAPI/MEPElement.hpp"
#include "ACAPI/MEPPort.hpp"
#include "ACAPI/MEPPipingPort.hpp"
#include "ACAPI/MEPVentilationPort.hpp"
#include "ACAPI/MEPCableCarrierPort.hpp"
#include "ACAPI/MEPRoutingElement.hpp"
#include "ACAPI/MEPRoutingElementDefault.hpp"
#include "ACAPI/MEPRoutingSegmentDefault.hpp"
#include "ACAPI/MEPRoutingNodeDefault.hpp"
#include "ACAPI/MEPRigidSegmentDefault.hpp"
#include "ACAPI/MEPBendDefault.hpp"
#include "ACAPI/MEPBend.hpp"
#include "ACAPI/MEPTransitionDefault.hpp"
#include "ACAPI/MEPBranchDefault.hpp"
#include "ACAPI/MEPTerminalDefault.hpp"
#include "ACAPI/MEPAccessoryDefault.hpp"
#include "ACAPI/MEPFittingDefault.hpp"
#include "ACAPI/MEPEquipmentDefault.hpp"
#include "ACAPI/MEPFlexibleSegmentDefault.hpp"
#include "ACAPI/MEPFlexibleSegment.hpp"
#include "ACAPI/MEPModifiableElement.hpp"

#include <optional>
#include <vector>

using namespace ACAPI::MEP;
#endif

#if defined (ServerMainVers_2900) && __has_include ("ACAPI/DomainAvailability.hpp")
#include "ACAPI/DomainAvailability.hpp"
#define TAPIR_HAS_MEP_DOMAIN_AVAILABILITY
#endif

#ifdef ServerMainVers_3000
#include "ACAPI/MEPElectricalPanel.hpp"
#include "ACAPI/MEPElectricalCircuit.hpp"
#include "ACAPI/MEPElectricalDevice.hpp"
#include "ACAPI/MEPElectricalProjectSettings.hpp"
#include "ACAPI/MEPElectricalPanelDefault.hpp"
#include "ACAPI/MEPElectricalDeviceDefault.hpp"
#endif

#ifdef ServerMainVers_2700
// Whether the element exists and is not an MEP element (an Object, a wall): every MEP element is an
// external element (API_ExternalElemID with the class ID of its MEP type). GetMEPPorts says so
// instead of the MEP API's error.
static bool IsExistingNonMEPElement (const API_Guid& elemGuid)
{
    API_Elem_Head header = {};
    header.guid = elemGuid;
    return ACAPI_Element_GetHeader (&header) == NoError && header.type.typeID != API_ExternalElemID;
}
#endif

#if defined (ServerMainVers_2700) && !defined (ServerMainVers_2800)

// The helpers of the Archicad 28 code below, for the MEP API of Archicad 27 (it has fewer connector
// shapes and settings). GetMEPPorts and GetMEPToolDefaults use them on Archicad 27.
static API_Guid MEPUniqueIDToAPIGuid (const ACAPI::MEP::UniqueID& id)
{
    return GSGuid2APIGuid (id.GetGuid ());
}

static GS::UniString DomainToString (Domain domain)
{
    switch (domain) {
        case Domain::Ventilation:  return "Ventilation";
        case Domain::Piping:       return "Piping";
        case Domain::CableCarrier: return "CableCarrier";
        default:                   return "Unknown";
    }
}

static std::optional<Domain> DomainFromString (const GS::UniString& domain)
{
    if (domain == "Ventilation") {
        return Domain::Ventilation;
    }
    if (domain == "Piping") {
        return Domain::Piping;
    }
    if (domain == "CableCarrier") {
        return Domain::CableCarrier;
    }
    return std::nullopt;
}

static GS::UniString ConnectorShapeToString (ConnectorShape shape)
{
    switch (shape) {
        case ConnectorShape::Rectangular: return "Rectangular";
        case ConnectorShape::Circular:    return "Circular";
        case ConnectorShape::UShape:      return "UShape";
        default:                          return "Unknown";
    }
}

static GS::UniString PreferredTransitionPlacementToString (PreferredTransitionPlacement placement)
{
    return placement == PreferredTransitionPlacement::LargeToSmall ? "LargeToSmall" : "SmallToLarge";
}

static GS::ObjectState CreateMEPSystemIdObjectState (const API_AttributeIndex& attributeIndex)
{
    return CreateGuidObjectState (GetAttributeGuidFromIndex (API_MEPSystemID, attributeIndex));
}

// The settings every port has (PortBase), read through the port class of the port's domain.
template <typename PortT>
static void AddMEPPortBaseDetails (GS::ObjectState& portOs, const ACAPI::MEP::UniqueID& portId, const PortT& port)
{
    portOs.Add ("portId", APIGuidToString (MEPUniqueIDToAPIGuid (portId)));
    portOs.Add ("mepElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (port.GetMEPElementId ())));
    portOs.Add ("name", port.GetName ());
    portOs.Add ("position", Create3DCoordinateObjectState (port.GetPosition ()));
    const Orientation orientation = port.GetOrientation ();
    portOs.Add ("direction", Create3DCoordinateObjectState (API_Coord3D { orientation.direction.x, orientation.direction.y, orientation.direction.z }));
    portOs.Add ("shape", ConnectorShapeToString (port.GetShape ()));
    portOs.Add ("width", port.GetWidth ());
    portOs.Add ("height", port.GetHeight ());
    portOs.Add ("domain", DomainToString (port.GetDomain ()));
    portOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (port.GetMEPSystem ()));
    // Archicad 27 tells whether the port is connected to another port; from Archicad 28 the ports
    // tell whether they are physically connected (isPhysicallyConnected).
    portOs.Add ("isConnected", port.IsConnected ());

    const std::optional<ACAPI::MEP::UniqueID> connectedPortId = port.GetConnectedPortId ();
    if (connectedPortId.has_value ()) {
        portOs.Add ("connectedPortId", APIGuidToString (MEPUniqueIDToAPIGuid (connectedPortId.value ())));
    }
    const std::optional<ACAPI::MEP::UniqueID> connectedElementId = port.GetConnectedMEPElementId ();
    if (connectedElementId.has_value ()) {
        portOs.Add ("connectedElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (connectedElementId.value ())));
    }
}

// GetMEPPorts on Archicad 27.
static GS::ObjectState GetMEPPortsOfArchicad27 (const GS::ObjectState& parameters)
{
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elements' parameter.");
    }

    GS::ObjectState response;
    const auto& elementPorts = response.AddList<GS::ObjectState> ("elementPorts");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (IsExistingNonMEPElement (elemGuid)) {
            elementPorts (CreateErrorResponse (APIERR_BADPARS, "The element is not an MEP element."));
            continue;
        }

        ACAPI::Result<Element> mepElement = Element::Get (Adapter::UniqueID (elemGuid));
        if (mepElement.IsErr ()) {
            elementPorts (CreateErrorResponse (mepElement.UnwrapErr ().kind, "Failed to get the MEP element."));
            continue;
        }
        if (!mepElement->Exists ()) {
            elementPorts (CreateErrorResponse (APIERR_BADID, "The MEP element was not found."));
            continue;
        }

        GS::ObjectState elementPortsOs;
        const auto& ports = elementPortsOs.AddList<GS::ObjectState> ("ports");

        for (const ACAPI::MEP::UniqueID& portId : mepElement->GetPortIDs ()) {
            ACAPI::Result<Port> port = Port::Get (portId);
            if (port.IsErr () || !port->Exists ()) {
                continue;
            }

            GS::ObjectState portOs;
            const Domain portDomain = port->GetDomain ();
            if (portDomain == Domain::Piping) {
                ACAPI::Result<PipingPort> pipingPort = PipingPort::Get (portId);
                if (pipingPort.IsOk ()) {
                    AddMEPPortBaseDetails (portOs, portId, *pipingPort);
                    portOs.Add ("outerDiameter", pipingPort->GetOuterDiameter ());
                    portOs.Add ("wallThickness", pipingPort->GetWallThickness ());
                    ports (portOs);
                    continue;
                }
            } else if (portDomain == Domain::Ventilation) {
                ACAPI::Result<VentilationPort> ventilationPort = VentilationPort::Get (portId);
                if (ventilationPort.IsOk ()) {
                    AddMEPPortBaseDetails (portOs, portId, *ventilationPort);
                    portOs.Add ("wallThickness", ventilationPort->GetWallThickness ());
                    ports (portOs);
                    continue;
                }
            } else if (portDomain == Domain::CableCarrier) {
                // Cable carrier ports have no settings besides those of every port.
                ACAPI::Result<CableCarrierPort> cableCarrierPort = CableCarrierPort::Get (portId);
                if (cableCarrierPort.IsOk ()) {
                    AddMEPPortBaseDetails (portOs, portId, *cableCarrierPort);
                    ports (portOs);
                    continue;
                }
            }

            AddMEPPortBaseDetails (portOs, portId, *port);
            ports (portOs);
        }

        elementPorts (elementPortsOs);
    }

    return response;
}

// Adds the details of a tool default when Archicad gives one; a default that cannot be created is left out.
template <typename DefaultT, typename CreateDetailsT>
static void AddMEPToolDefault (GS::ObjectState& os, const char* fieldName, ACAPI::Result<DefaultT> toolDefault, CreateDetailsT&& createDetails)
{
    if (toolDefault.IsOk ()) {
        os.Add (fieldName, createDetails (*toolDefault));
    }
}

// The library part, the insulation and the shapes of the ports of a terminal, accessory, fitting,
// equipment or branch default. Archicad 27 gives only the shape of the ports of a default.
static GS::ObjectState CreateMEPElementDefaultDetails (const ACAPI::MEP::ElementDefault& elementDefault)
{
    GS::ObjectState elementOs;
    elementOs.Add ("libraryPartId", CreateGuidObjectState (elementDefault.GetObjectId ()));
    const std::optional<double> insulationThickness = elementDefault.GetInsulationThickness ();
    if (insulationThickness.has_value ()) {
        elementOs.Add ("insulationThickness", insulationThickness.value ());
    }
    const auto& ports = elementOs.AddList<GS::ObjectState> ("ports");
    const uint32_t portCount = elementDefault.GetPortCount ();
    for (uint32_t portIndex = 0; portIndex < portCount; ++portIndex) {
        ACAPI::Result<ConnectorShape> shape = elementDefault.GetShapeOfPort (portIndex);
        if (shape.IsErr ()) {
            continue;
        }
        GS::ObjectState portOs;
        portOs.Add ("index", static_cast<Int32> (portIndex));
        portOs.Add ("shape", ConnectorShapeToString (shape.Unwrap ()));
        ports (portOs);
    }
    return elementOs;
}

// The routing tool default of a domain, read from the defaults of the routing element, its segments,
// its nodes and their bends (elbows) and transitions. Nothing when Archicad gives none for the domain.
static std::optional<GS::ObjectState> CreateRoutingToolDefaultDetails (Domain domain)
{
    ACAPI::Result<RoutingElementDefault> routingElementDefault = CreateRoutingElementDefault (domain);
    ACAPI::Result<RoutingSegmentDefault> segmentDefault = CreateRoutingSegmentDefault (domain);
    ACAPI::Result<RoutingNodeDefault> nodeDefault = CreateRoutingNodeDefault (domain);
    if (routingElementDefault.IsErr () || segmentDefault.IsErr () || nodeDefault.IsErr ()) {
        return std::nullopt;
    }

    GS::ObjectState routingElementOs;
    routingElementOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (routingElementDefault->GetMEPSystem ()));

    GS::ObjectState segmentOs;
    segmentOs.Add ("crossSectionShape", ConnectorShapeToString (segmentDefault->GetCrossSectionShape ()));
    segmentOs.Add ("crossSectionWidth", segmentDefault->GetCrossSectionWidth ());
    segmentOs.Add ("crossSectionHeight", segmentDefault->GetCrossSectionHeight ());
    segmentOs.Add ("preferenceTableId", segmentDefault->GetPreferenceTableId ().GetGuid ().ToUniString ());
    routingElementOs.Add ("routingSegment", segmentOs);

    GS::ObjectState nodeOs;
    nodeOs.Add ("preferredTransitionPlacement", PreferredTransitionPlacementToString (nodeDefault->GetPreferredTransitionPlacement ()));
    // Archicad 27 calls the elbows bends.
    ACAPI::Result<BendDefault> bendDefault = CreateBendDefault (domain);
    if (bendDefault.IsOk ()) {
        GS::ObjectState elbowOs;
        elbowOs.Add ("factorRadius", bendDefault->GetFactorRadius ());
        nodeOs.Add ("elbow", elbowOs);
    }
    ACAPI::Result<TransitionDefault> transitionDefault = CreateTransitionDefault (domain);
    if (transitionDefault.IsOk ()) {
        GS::ObjectState transitionOs;
        transitionOs.Add ("angle", transitionDefault->GetAngle ());
        transitionOs.Add ("offsetY", transitionDefault->GetOffsetY ());
        transitionOs.Add ("offsetZ", transitionDefault->GetOffsetZ ());
        nodeOs.Add ("transition", transitionOs);
    }
    routingElementOs.Add ("routingNode", nodeOs);
    return routingElementOs;
}

// GetMEPToolDefaults on Archicad 27.
static GS::ObjectState GetMEPToolDefaultsOfArchicad27 (const GS::ObjectState& parameters)
{
    GS::Array<GS::UniString> domainNames;
    if (!parameters.Get ("domains", domainNames)) {
        domainNames.Push ("Ventilation");
        domainNames.Push ("Piping");
        domainNames.Push ("CableCarrier");
    }

    // The domains are checked before anything is read.
    std::vector<Domain> domains;
    for (const GS::UniString& domainName : domainNames) {
        const std::optional<Domain> domain = DomainFromString (domainName);
        if (!domain.has_value ()) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid value in the 'domains' parameter.");
        }
        domains.push_back (domain.value ());
    }

    // Each Create*Default call gives a copy of the current settings of that tool; nothing is changed.
    GS::ObjectState response;
    const auto& toolDefaults = response.AddList<GS::ObjectState> ("toolDefaults");
    for (const Domain domain : domains) {
        GS::ObjectState domainOs;
        domainOs.Add ("domain", DomainToString (domain));
        const std::optional<GS::ObjectState> routingElementOs = CreateRoutingToolDefaultDetails (domain);
        if (routingElementOs.has_value ()) {
            domainOs.Add ("routingElement", routingElementOs.value ());
        }
        AddMEPToolDefault (domainOs, "rigidSegment", CreateRigidSegmentDefault (domain), [] (const RigidSegmentDefault& d) {
            GS::ObjectState rigidSegmentOs;
            rigidSegmentOs.Add ("shape", ConnectorShapeToString (d.GetShape ()));
            rigidSegmentOs.Add ("width", d.GetWidth ());
            rigidSegmentOs.Add ("height", d.GetHeight ());
            const std::optional<double> insulationThickness = d.GetInsulationThickness ();
            if (insulationThickness.has_value ()) {
                rigidSegmentOs.Add ("insulationThickness", insulationThickness.value ());
            }
            return rigidSegmentOs;
        });
        AddMEPToolDefault (domainOs, "branch", CreateBranchDefault (domain), [] (const BranchDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        // The Flexible Segment tool of Archicad 27 has the Ventilation domain only.
        if (domain == Domain::Ventilation) {
            AddMEPToolDefault (domainOs, "flexibleSegment", CreateFlexibleSegmentDefault (), [] (const FlexibleSegmentDefault& d) {
                GS::ObjectState flexibleSegmentOs;
                flexibleSegmentOs.Add ("shape", ConnectorShapeToString (d.GetShape ()));
                flexibleSegmentOs.Add ("width", d.GetWidth ());
                flexibleSegmentOs.Add ("height", d.GetHeight ());
                return flexibleSegmentOs;
            });
        }
        AddMEPToolDefault (domainOs, "terminal", CreateTerminalDefault (domain), [] (const TerminalDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        AddMEPToolDefault (domainOs, "accessory", CreateAccessoryDefault (domain), [] (const AccessoryDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        AddMEPToolDefault (domainOs, "fitting", CreateFittingDefault (domain), [] (const FittingDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        toolDefaults (domainOs);
    }
    AddMEPToolDefault (response, "equipment", CreateEquipmentDefault (), [] (const EquipmentDefault& d) {
        return CreateMEPElementDefaultDetails (d);
    });

    return response;
}

#endif

#ifdef ServerMainVers_2800

static API_Guid MEPUniqueIDToAPIGuid (const ACAPI::MEP::UniqueID& id)
{
    return GSGuid2APIGuid (id.GetGuid ());
}

// The text to append to the error of an MEP element that Archicad did not place, or a preference table
// it did not add, when the license of this Archicad has no MEP domain (GetProductVersionInfo lists it in
// 'availableDomains'). Archicad then refuses these without saying why (#3524). Empty when the MEP
// domain is available or this Archicad cannot tell.
static GS::UniString MEPDomainUnavailableNote ()
{
#ifdef TAPIR_HAS_MEP_DOMAIN_AVAILABILITY
    if (!ACAPI::IsDomainAvailable (ACAPI::Domain::MEP)) {
        return " The MEP domain is not available in the license of this Archicad (see 'availableDomains' of GetProductVersionInfo), which is most likely why Archicad refused it.";
    }
#endif
    return GS::UniString ();
}

// Changes header fields of one element through the classic element API, for what the MEP API has no
// setter for. setFields sets the fields on the header and on the mask, or returns false when they
// already have the wanted values, and then nothing is changed.
static GSErrCode ChangeHeaderOfElement (const API_Guid& elemGuid, const std::function<bool (API_Elem_Head& header, API_Element& mask)>& setFields)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    if (!setFields (element.header, mask)) {
        return NoError;
    }
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

static GSErrCode SetLayerOfElement (const API_Guid& elemGuid, const API_AttributeIndex& layerIndex)
{
    return ChangeHeaderOfElement (elemGuid, [&] (API_Elem_Head& header, API_Element& mask) {
        ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, layer);
        header.layer = layerIndex;
        return true;
    });
}

// The layer given for a new routing element has to exist and must not be locked, since an element
// on a locked layer cannot be changed. Returns the error response for a layer that cannot be used.
static GS::Optional<GS::ObjectState> GetErrorIfLayerNotUsable (Int32 layerIndex)
{
    API_Attribute layerAttr = {};
    layerAttr.header.typeID = API_LayerID;
    layerAttr.header.index = ACAPI_CreateAttributeIndex (layerIndex);
    if (ACAPI_Attribute_Get (&layerAttr) != NoError) {
        return CreateErrorResponse (APIERR_BADINDEX, "The 'layerIndex' parameter does not refer to an existing layer.");
    }
    if ((layerAttr.header.flags & APILay_Locked) != 0) {
        return CreateErrorResponse (APIERR_LOCKEDLAY, "The layer given by the 'layerIndex' parameter is locked.");
    }
    return GS::NoValue;
}

// Sets the home story of one element through the classic element API; the MEP API has no home
// story setter (Graphisoft's MEP_Test example changes it the same way).
static GSErrCode SetFloorIndexOfElement (const API_Guid& elemGuid, short floorIndex)
{
    return ChangeHeaderOfElement (elemGuid, [&] (API_Elem_Head& header, API_Element& mask) {
        if (header.floorInd == floorIndex) {
            return false;
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
        header.floorInd = floorIndex;
        return true;
    });
}

// Calls changeElement for a routing element and for all its parts: routing segments, rigid segments,
// elbows (bends in Archicad 28) and transitions. Changing only the routing element did not
// always move the parts that carry the geometry. Runs inside the caller's undoable command. Every
// part is tried; the first error is returned.
static GSErrCode ChangeRoutingElementAndParts (const ACAPI::MEP::UniqueID& routingElementId, const std::function<GSErrCode (const API_Guid&)>& changeElement)
{
    GSErrCode firstErr = NoError;
    const auto changePart = [&] (const ACAPI::MEP::UniqueID& id) {
        const GSErrCode err = changeElement (MEPUniqueIDToAPIGuid (id));
        if (firstErr == NoError) {
            firstErr = err;
        }
    };

    changePart (routingElementId);
    auto routingElement = RoutingElement::Get (routingElementId);
    if (routingElement.IsErr ()) {
        return firstErr != NoError ? firstErr : routingElement.UnwrapErr ().kind;
    }
    for (const auto& segmentId : routingElement->GetRoutingSegmentIds ()) {
        changePart (segmentId);
        auto segment = RoutingSegment::Get (segmentId);
        if (segment.IsOk ()) {
            for (const auto& rigidSegmentId : segment->GetRigidSegmentIds ()) {
                changePart (rigidSegmentId);
            }
        }
    }
    for (const auto& nodeId : routingElement->GetRoutingNodeIds ()) {
        changePart (nodeId);
        auto node = RoutingNode::Get (nodeId);
        if (node.IsOk ()) {
#ifdef ServerMainVers_2900
            for (const auto& elbowId : node->GetElbowIds ()) {
                changePart (elbowId);
            }
#else
            // Archicad 28 calls the elbows bends (RoutingNode::GetBendIds).
            for (const auto& bendId : node->GetBendIds ()) {
                changePart (bendId);
            }
#endif
            for (const auto& transitionId : node->GetTransitionIds ()) {
                changePart (transitionId);
            }
        }
    }
    return firstErr;
}

static GSErrCode SetLayerOfRoutingElement (const ACAPI::MEP::UniqueID& routingElementId, const API_AttributeIndex& layerIndex)
{
    return ChangeRoutingElementAndParts (routingElementId, [&] (const API_Guid& elemGuid) {
        return SetLayerOfElement (elemGuid, layerIndex);
    });
}

std::vector<API_Guid> GetMEPRouteBodyPartGuids (const API_Guid& elemGuid)
{
    std::vector<API_Guid> partGuids;
    const auto addRigidSegmentsOf = [&] (const ACAPI::MEP::UniqueID& segmentId) {
        auto segment = RoutingSegment::Get (segmentId);
        if (segment.IsOk ()) {
            for (const auto& rigidSegmentId : segment->GetRigidSegmentIds ()) {
                partGuids.push_back (MEPUniqueIDToAPIGuid (rigidSegmentId));
            }
        }
    };

    auto routingElement = RoutingElement::Get (Adapter::UniqueID (elemGuid));
    if (routingElement.IsErr ()) {
        addRigidSegmentsOf (Adapter::UniqueID (elemGuid));
        return partGuids;
    }
    for (const auto& segmentId : routingElement->GetRoutingSegmentIds ()) {
        addRigidSegmentsOf (segmentId);
    }
    for (const auto& nodeId : routingElement->GetRoutingNodeIds ()) {
        auto node = RoutingNode::Get (nodeId);
        if (node.IsErr ()) {
            continue;
        }
#ifdef ServerMainVers_2900
        for (const auto& elbowId : node->GetElbowIds ()) {
            partGuids.push_back (MEPUniqueIDToAPIGuid (elbowId));
        }
#else
        for (const auto& bendId : node->GetBendIds ()) {
            partGuids.push_back (MEPUniqueIDToAPIGuid (bendId));
        }
#endif
        for (const auto& transitionId : node->GetTransitionIds ()) {
            partGuids.push_back (MEPUniqueIDToAPIGuid (transitionId));
        }
    }
    return partGuids;
}

// The points that define where a placed MEP element is: the node positions of a routing element,
// the anchor point of any other MEP element. Empty if they cannot be read.
static std::vector<API_Coord3D> GetMEPElementPositions (const ACAPI::MEP::UniqueID& elemId, bool isRoutingElement)
{
    std::vector<API_Coord3D> positions;
    if (isRoutingElement) {
        auto routingElement = RoutingElement::Get (elemId);
        if (routingElement.IsOk ()) {
            for (const auto& nodeId : routingElement->GetRoutingNodeIds ()) {
                auto node = RoutingNode::Get (nodeId);
                if (node.IsOk ()) {
                    positions.push_back (node->GetPosition ());
                }
            }
        }
    } else {
        auto element = Element::Get (elemId);
        if (element.IsOk ()) {
            positions.push_back (element->GetAnchorPoint ());
        }
    }
    return positions;
}

static bool AreSamePositions (const std::vector<API_Coord3D>& positions1, const std::vector<API_Coord3D>& positions2)
{
    if (positions1.size () != positions2.size ()) {
        return false;
    }
    constexpr double Tolerance = 1e-5;
    for (size_t i = 0; i < positions1.size (); ++i) {
        if (std::fabs (positions1[i].x - positions2[i].x) > Tolerance ||
            std::fabs (positions1[i].y - positions2[i].y) > Tolerance ||
            std::fabs (positions1[i].z - positions2[i].z) > Tolerance) {
            return false;
        }
    }
    return true;
}

// The 'floorIndex' of an item of CreateMEPRoutingElements or CreateMEPElements. Returns an error
// response for an index that is not a story of the project, nullopt in floorIndex when not given.
// The callers read the stories once before their loop over the items.
static GS::Optional<GS::ObjectState> GetFloorIndexParameter (const GS::ObjectState& itemData, const Stories& stories, std::optional<short>& floorIndex)
{
    floorIndex.reset ();
    Int32 floorIndexValue = 0;
    if (!GetIndexValue (itemData, "floorIndex", floorIndexValue)) {
        return GS::NoValue;
    }
    if (floorIndexValue < std::numeric_limits<short>::min () || floorIndexValue > std::numeric_limits<short>::max () ||
        stories.find (static_cast<short> (floorIndexValue)) == stories.end ()) {
        return CreateErrorResponse (APIERR_BADINDEX, "The 'floorIndex' parameter does not refer to an existing story; nothing was placed.");
    }
    floorIndex = static_cast<short> (floorIndexValue);
    return GS::NoValue;
}

// Moves an MEP element back to the points GetMEPElementPositions read: the node positions of a
// routing element, the anchor point of any other MEP element.
static void SetMEPElementPositions (const ACAPI::MEP::UniqueID& elemId, bool isRoutingElement, const std::vector<API_Coord3D>& positions)
{
    if (isRoutingElement) {
        auto routingElement = RoutingElement::Get (elemId);
        if (routingElement.IsErr ()) {
            return;
        }
        const std::vector<ACAPI::MEP::UniqueID> nodeIds = routingElement->GetRoutingNodeIds ();
        if (nodeIds.size () != positions.size ()) {
            return;
        }
        for (size_t i = 0; i < nodeIds.size (); ++i) {
            auto node = RoutingNode::Get (nodeIds[i]);
            if (node.IsOk ()) {
                node->Modify ([&] (RoutingNode::Modifier& modifier) {
                    modifier.SetPosition (positions[i]);
                }, "Set Home Story of MEP Element");
            }
        }
    } else if (positions.size () == 1) {
        auto element = ModifiableElement::Get (elemId);
        if (element.IsOk ()) {
            element->Modify ([&] (ModifiableElementBase::Modifier& modifier) {
                modifier.SetAnchorPoint (positions[0]);
            }, "Set Home Story of MEP Element");
        }
    }
}

// Why SetHomeStoryOfMEPElement left the home story as it was.
struct HomeStoryError {
    GSErrCode       code;
    GS::UniString   reason;
};

// Moves an MEP element (a routing element with all its parts) to the given home story, keeping its
// coordinates absolute. Archicad places MEP elements on a home story derived from the active story,
// and the MEP API has no setter for it, so the classic element API is used. That change keeps the
// element's height above its home story, so it moves the element by the difference of the two story
// levels; the node positions (the anchor point) are then put back. If they cannot be put back, the
// home story is set back too. Runs inside the caller's undoable command.
static std::optional<HomeStoryError> SetHomeStoryOfMEPElement (const ACAPI::MEP::UniqueID& elemId, bool isRoutingElement, short floorIndex)
{
    const API_Guid elemGuid = MEPUniqueIDToAPIGuid (elemId);

    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return HomeStoryError { err, "its home story could not be read" };
    }
    const short originalFloorIndex = element.header.floorInd;
    if (originalFloorIndex == floorIndex) {
        return std::nullopt;
    }

    const auto setFloorIndex = [&] (short newFloorIndex) -> GSErrCode {
        if (isRoutingElement) {
            return ChangeRoutingElementAndParts (elemId, [&] (const API_Guid& partGuid) {
                return SetFloorIndexOfElement (partGuid, newFloorIndex);
            });
        }
        return SetFloorIndexOfElement (elemGuid, newFloorIndex);
    };
    const auto setFloorIndexBack = [&] (const std::vector<API_Coord3D>& positions) {
        setFloorIndex (originalFloorIndex);
        if (!AreSamePositions (positions, GetMEPElementPositions (elemId, isRoutingElement))) {
            SetMEPElementPositions (elemId, isRoutingElement, positions);
        }
    };

    const std::vector<API_Coord3D> positionsBefore = GetMEPElementPositions (elemId, isRoutingElement);
    if (positionsBefore.empty ()) {
        return HomeStoryError { APIERR_GENERAL, "its position could not be read" };
    }
    err = setFloorIndex (floorIndex);
    if (err != NoError) {
        setFloorIndexBack (positionsBefore);
        return HomeStoryError { err, "its home story could not be set" };
    }

    if (!AreSamePositions (positionsBefore, GetMEPElementPositions (elemId, isRoutingElement))) {
        SetMEPElementPositions (elemId, isRoutingElement, positionsBefore);
        if (!AreSamePositions (positionsBefore, GetMEPElementPositions (elemId, isRoutingElement))) {
            setFloorIndexBack (positionsBefore);
            return HomeStoryError { APIERR_GENERAL, "its position could not be kept on the new home story, so its home story was left unchanged" };
        }
    }
    return std::nullopt;
}

// The error response of a CreateMEPRoutingElements or CreateMEPElements item whose element was
// placed but could not be moved to the 'floorIndex' home story.
static GS::ObjectState CreatePlacedButHomeStoryErrorResponse (const ACAPI::MEP::UniqueID& placedId, const HomeStoryError& error)
{
    return CreateErrorResponse (error.code, GS::UniString::Printf ("The MEP element with guid %T was placed, but %T.",
        APIGuidToString (MEPUniqueIDToAPIGuid (placedId)).ToPrintf (), error.reason.ToPrintf ()));
}

// Sets the insulation of an MEP element default (rigid segment, elbow, bend or transition); a
// thickness of 0 removes it.
template<class ElementDefaultType>
static bool SetInsulationOfDefault (ElementDefaultType& elementDefault, double insulationThickness)
{
    bool setterSucceeded = true;
    ACAPI::Result<void> result = elementDefault.Modify ([&](auto& modifier) {
        if (insulationThickness > 0.0) {
            setterSucceeded = modifier.SetInsulationThickness (insulationThickness).IsOk ();
        } else {
            modifier.RemoveInsulation ();
        }
    });
    return result.IsOk () && setterSucceeded;
}

// Sets the insulation in the defaults of a routing element, which its uncustomized segments and nodes
// follow and its settings show.
static bool SetInsulationOfRoutingElementDefaults (RoutingElement& routingElement, double insulationThickness)
{
    RoutingSegmentDefault routingSegmentDefault = routingElement.GetRoutingSegmentDefaultParameters ();
    RigidSegmentDefault rigidSegmentDefault = routingSegmentDefault.GetRigidSegmentDefault ();
    if (!SetInsulationOfDefault (rigidSegmentDefault, insulationThickness) ||
        routingSegmentDefault.Modify ([&](RoutingSegmentDefault::Modifier& modifier) {
            modifier.SetRigidSegmentDefault (rigidSegmentDefault);
        }).IsErr ()) {
        return false;
    }

    RoutingNodeDefault routingNodeDefault = routingElement.GetRoutingNodeDefaultParameters ();
#ifdef ServerMainVers_2900
    ElbowDefault elbowDefault = routingNodeDefault.GetElbowDefault ();
#else
    BendDefault elbowDefault = routingNodeDefault.GetBendDefault ();
#endif
    TransitionDefault transitionDefault = routingNodeDefault.GetTransitionDefault ();
    if (!SetInsulationOfDefault (elbowDefault, insulationThickness) ||
        !SetInsulationOfDefault (transitionDefault, insulationThickness) ||
        routingNodeDefault.Modify ([&](RoutingNodeDefault::Modifier& modifier) {
#ifdef ServerMainVers_2900
            modifier.SetElbowDefault (elbowDefault);
#else
            modifier.SetBendDefault (elbowDefault);
#endif
            modifier.SetTransitionDefault (transitionDefault);
        }).IsErr ()) {
        return false;
    }

    bool settersSucceeded = true;
    ACAPI::Result<void> result = routingElement.Modify ([&](RoutingElement::Modifier& modifier) {
        settersSucceeded &= modifier.SetRoutingSegmentDefaultParameters (routingSegmentDefault).IsOk ();
        settersSucceeded &= modifier.SetRoutingNodeDefaultParameters (routingNodeDefault).IsOk ();
    }, "Modify Insulation of Routing Element");
    return result.IsOk () && settersSucceeded;
}

// Sets the insulation of a routing element, as Insulation in its settings does: in its defaults,
// in the rigid segment defaults of each segment, and in the elbow (bend in Archicad 28) and
// transition defaults of each node, without which the existing elbows and transitions keep their
// insulation. Every part is tried; returns whether all of them succeeded.
static bool SetInsulationOfRoutingElement (RoutingElement& routingElement, double insulationThickness)
{
    bool success = SetInsulationOfRoutingElementDefaults (routingElement, insulationThickness);

    for (const auto& segmentId : routingElement.GetRoutingSegmentIds ()) {
        auto segment = RoutingSegment::Get (segmentId);
        if (segment.IsErr ()) {
            success = false;
            continue;
        }
        RigidSegmentDefault rigidSegmentDefault = segment->GetRigidSegmentDefaultParameters ();
        if (!SetInsulationOfDefault (rigidSegmentDefault, insulationThickness)) {
            success = false;
            continue;
        }
        bool setterSucceeded = true;
        ACAPI::Result<void> result = segment->Modify ([&](RoutingSegment::Modifier& modifier) {
            setterSucceeded = modifier.SetRigidSegmentDefaultParameters (rigidSegmentDefault).IsOk ();
        }, "Modify Insulation of Routing Segment");
        success &= result.IsOk () && setterSucceeded;
    }

    for (const auto& nodeId : routingElement.GetRoutingNodeIds ()) {
        auto node = RoutingNode::Get (nodeId);
        if (node.IsErr ()) {
            success = false;
            continue;
        }
#ifdef ServerMainVers_2900
        ElbowDefault elbowDefault = node->GetElbowDefaultParameters ();
#else
        BendDefault elbowDefault = node->GetBendDefaultParameters ();
#endif
        TransitionDefault transitionDefault = node->GetTransitionDefaultParameters ();
        if (!SetInsulationOfDefault (elbowDefault, insulationThickness) || !SetInsulationOfDefault (transitionDefault, insulationThickness)) {
            success = false;
            continue;
        }
        bool settersSucceeded = true;
        ACAPI::Result<void> result = node->Modify ([&](RoutingNode::Modifier& modifier) {
#ifdef ServerMainVers_2900
            settersSucceeded &= modifier.SetElbowDefaultParameters (elbowDefault).IsOk ();
#else
            settersSucceeded &= modifier.SetBendDefaultParameters (elbowDefault).IsOk ();
#endif
            settersSucceeded &= modifier.SetTransitionDefaultParameters (transitionDefault).IsOk ();
        }, "Modify Insulation of Routing Node");
        success &= result.IsOk () && settersSucceeded;
    }
    return success;
}

static GS::UniString DomainToString (Domain domain)
{
    switch (domain) {
        case Domain::Ventilation:  return "Ventilation";
        case Domain::Piping:       return "Piping";
        case Domain::CableCarrier: return "CableCarrier";
        default:                   return "Unknown";
    }
}

static std::optional<Domain> DomainFromString (const GS::UniString& domain)
{
    if (domain == "Ventilation") {
        return Domain::Ventilation;
    }
    if (domain == "Piping") {
        return Domain::Piping;
    }
    if (domain == "CableCarrier") {
        return Domain::CableCarrier;
    }
    return std::nullopt;
}

// Archicad has a Flexible Segment tool for ducts and pipes only. Asked for the flexible segment default
// of the CableCarrier domain, FlexibleSegmentDefault::Create ends Archicad (BugReporter::Terminate,
// "Default does not exists with CableCarrier domain.") instead of returning an error, so nothing asks.
static bool HasFlexibleSegmentTool (Domain domain)
{
    return domain == Domain::Ventilation || domain == Domain::Piping;
}

// Calls a modifier function that returns either nothing or an ACAPI::Result, and gives back its error code, if any.
template <typename CallT>
static std::optional<GSErrCode> GetErrorOfCall (CallT&& call)
{
    if constexpr (std::is_void_v<decltype (call ())>) {
        call ();
        return std::nullopt;
    } else {
        auto result = call ();
        if (result.IsErr ()) {
            return result.UnwrapErr ().kind;
        }
        return std::nullopt;
    }
}

static GS::UniString ConnectorShapeToString (ConnectorShape shape)
{
    switch (shape) {
        case ConnectorShape::Rectangular: return "Rectangular";
        case ConnectorShape::Circular:    return "Circular";
        case ConnectorShape::Oval:        return "Oval";
        case ConnectorShape::UShape:      return "UShape";
        default:                          return "Unknown";
    }
}

static std::optional<ConnectorShape> ConnectorShapeFromString (const GS::UniString& shape)
{
    if (shape == "Rectangular") {
        return ConnectorShape::Rectangular;
    }
    if (shape == "Circular") {
        return ConnectorShape::Circular;
    }
    if (shape == "Oval") {
        return ConnectorShape::Oval;
    }
    if (shape == "UShape") {
        return ConnectorShape::UShape;
    }
    return std::nullopt;
}

// The MEP enums below go over JSON as the names of their values (MEPEnums.hpp, from Archicad 29
// MEPTypes.hpp).
template <typename EnumT>
struct MEPEnumName {
    EnumT       value;
    const char* name;
};

// Adds the name of the value; a value without a name is left out of the response.
template <typename EnumT, size_t N>
static void AddMEPEnumName (GS::ObjectState& os, const char* fieldName, const MEPEnumName<EnumT> (&names)[N], EnumT value)
{
    for (const MEPEnumName<EnumT>& entry : names) {
        if (entry.value == value) {
            os.Add (fieldName, GS::UniString (entry.name));
            return;
        }
    }
}

template <typename EnumT, size_t N>
static std::optional<EnumT> MEPEnumFromString (const MEPEnumName<EnumT> (&names)[N], const GS::UniString& name)
{
    for (const MEPEnumName<EnumT>& entry : names) {
        if (name == entry.name) {
            return entry.value;
        }
    }
    return std::nullopt;
}

static const MEPEnumName<ConnectionStyle> ConnectionStyleNames[] = {
    { ConnectionStyle::SimpleBody, "SimpleBody" },
    { ConnectionStyle::Flanged,    "Flanged" },
    { ConnectionStyle::Welded,     "Welded" }
};

static const MEPEnumName<PreferredTransitionPlacement> PreferredTransitionPlacementNames[] = {
    { PreferredTransitionPlacement::SmallToLarge, "SmallToLarge" },
    { PreferredTransitionPlacement::LargeToSmall, "LargeToSmall" }
};

static const MEPEnumName<FlowDirection> FlowDirectionNames[] = {
    { FlowDirection::FlowNotDefined, "FlowNotDefined" },
    { FlowDirection::FlowIn,         "FlowIn" },
    { FlowDirection::FlowOut,        "FlowOut" }
};

#ifdef ServerMainVers_2900
static const MEPEnumName<CutPlanePosition> CutPlanePositionNames[] = {
    { CutPlanePosition::AtUpperDisplayLimit, "AtUpperDisplayLimit" },
    { CutPlanePosition::ByViewSettings,      "ByViewSettings" }
};

static const MEPEnumName<FloorPlanDisplayOption> FloorPlanDisplayOptionNames[] = {
    { FloorPlanDisplayOption::Projected,             "Projected" },
    { FloorPlanDisplayOption::ProjectedWithOverhead, "ProjectedWithOverhead" },
    { FloorPlanDisplayOption::Symbolic,              "Symbolic" },
    { FloorPlanDisplayOption::ByMVO,                 "ByMVO" }
};

static const MEPEnumName<ShowProjection> ShowProjectionNames[] = {
    { ShowProjection::ToFloorPlanRange,       "ToFloorPlanRange" },
    { ShowProjection::ToAbsoluteDisplayLimit, "ToAbsoluteDisplayLimit" },
    { ShowProjection::EntireElement,          "EntireElement" }
};

static const MEPEnumName<OnStoryVisibility> OnStoryVisibilityNames[] = {
    { OnStoryVisibility::AllRelevantStories, "AllRelevantStories" },
    { OnStoryVisibility::HomeStoryOnly,      "HomeStoryOnly" }
};
#endif

// Classifies an MEP element based on its classID; empty for non-MEP classIDs.
static GS::UniString GetMEPElementTypeName (const API_Guid& classId)
{
    if (IsRoutingElement (classId)) {
        return "RoutingElement";
    }
    if (IsRigidSegment (classId)) {
        return "RigidSegment";
    }
#ifdef ServerMainVers_2900
    if (IsElbow (classId)) {
        return "Elbow";
    }
#else
    if (IsBend (classId)) {
        return "Elbow";
    }
#endif
    if (IsTransition (classId)) {
        return "Transition";
    }
    if (IsBranch (classId)) {
        return "Branch";
    }
    if (IsTerminal (classId)) {
        return "Terminal";
    }
    if (IsAccessory (classId)) {
        return "Accessory";
    }
    if (IsEquipment (classId)) {
        return "Equipment";
    }
    if (IsFitting (classId)) {
        return "Fitting";
    }
    if (IsFlexibleSegment (classId)) {
        return "FlexibleSegment";
    }
    if (IsTakeOff (classId)) {
        return "TakeOff";
    }
#ifdef ServerMainVers_3000
    if (IsElectricalPanel (classId)) {
        return "ElectricalPanel";
    }
    if (IsElectricalDevice (classId)) {
        return "ElectricalDevice";
    }
    if (IsElectricalCircuit (classId)) {
        return "ElectricalCircuit";
    }
#endif
    return "";
}

static GS::UniString GetMEPElementDomainName (const API_Guid& classId)
{
    if (IsVentilation (classId)) {
        return "Ventilation";
    }
    if (IsPiping (classId)) {
        return "Piping";
    }
    if (IsCableCarrier (classId)) {
        return "CableCarrier";
    }
    return "";
}

static GS::ObjectState CreateMEPSystemIdObjectState (const API_AttributeIndex& attributeIndex)
{
    return CreateGuidObjectState (GetAttributeGuidFromIndex (API_MEPSystemID, attributeIndex));
}

#ifdef ServerMainVers_2900
// Changes the given keys of the elbow and transition defaults of a routing node default (the
// 'defaults.routingNode' of CreateMEPRoutingElements). Only the in-memory default is changed, not the
// routing tool's settings. Returns the error of the first setter that failed.
static std::optional<ACAPI::Error> ApplyRoutingNodeDefaults (RoutingNodeDefault& nodeDefault, const GS::ObjectState& nodeDefaults)
{
    std::optional<ACAPI::Error> firstError;
    const GS::ObjectState* elbowDefaults = nodeDefaults.Get ("elbow");
    const GS::ObjectState* transitionDefaults = nodeDefaults.Get ("transition");

    ElbowDefault elbowDefault = nodeDefault.GetElbowDefault ();
    if (elbowDefaults != nullptr) {
        API_Guid preferenceTableGuid = APINULLGuid;
        double factorRadius = 0.0;
        // An unreadable preferenceTableId is rejected by the caller before this runs.
        const bool hasPreferenceTableId = GetOptionalGuidField (*elbowDefaults, "preferenceTableId", preferenceTableGuid) == OptionalGuidField::Valid;
        const bool hasFactorRadius = elbowDefaults->Get ("factorRadius", factorRadius);
        elbowDefault.Modify ([&](ElbowDefault::Modifier& modifier) {
            // The preference table first, the radius factor is meant for the new table.
            if (hasPreferenceTableId) {
                ACAPI::Result<void> result = modifier.SetPreferenceTable (Adapter::UniqueID (preferenceTableGuid));
                if (result.IsErr () && !firstError.has_value ()) {
                    firstError = result.UnwrapErr ();
                }
            }
            if (hasFactorRadius) {
                ACAPI::Result<void> result = modifier.SetFactorRadius (factorRadius);
                if (result.IsErr () && !firstError.has_value ()) {
                    firstError = result.UnwrapErr ();
                }
            }
        });
    }

    TransitionDefault transitionDefault = nodeDefault.GetTransitionDefault ();
    if (transitionDefaults != nullptr) {
        API_Guid preferenceTableGuid = APINULLGuid;
        if (GetOptionalGuidField (*transitionDefaults, "preferenceTableId", preferenceTableGuid) == OptionalGuidField::Valid) {
            transitionDefault.Modify ([&](TransitionDefault::Modifier& modifier) {
                ACAPI::Result<void> result = modifier.SetPreferenceTable (Adapter::UniqueID (preferenceTableGuid));
                if (result.IsErr () && !firstError.has_value ()) {
                    firstError = result.UnwrapErr ();
                }
            });
        }
    }

    if (firstError.has_value ()) {
        return firstError;
    }
    nodeDefault.Modify ([&](RoutingNodeDefault::Modifier& modifier) {
        if (elbowDefaults != nullptr) {
            modifier.SetElbowDefault (elbowDefault);
        }
        if (transitionDefaults != nullptr) {
            modifier.SetTransitionDefault (transitionDefault);
        }
    });
    return std::nullopt;
}
#endif

// Changes the insulation of a terminal, accessory, fitting or equipment default (the 'defaults' of
// CreateMEPElements) before it is placed. Only the in-memory default is changed, not the tool's settings.
template <typename DefaultT>
static ACAPI::Result<void> ApplyMEPElementDefaults (DefaultT& elemDefault, const GS::ObjectState& defaults)
{
    return elemDefault.Modify ([&](ACAPI::MEP::ElementDefault::Modifier& modifier) -> ACAPI::Result<void> {
        bool removeInsulation = false;
        if (defaults.Get ("removeInsulation", removeInsulation) && removeInsulation) {
            modifier.RemoveInsulation ();
        }
        double insulationThickness = 0.0;
        if (defaults.Get ("insulationThickness", insulationThickness)) {
            return modifier.SetInsulationThickness (insulationThickness);
        }
        return ACAPI::Ok ();
    });
}

// Resolves an optional 'mepSystemId' of CreateMEPElements. Returns false if it is given but is not an MEP system.
static bool ResolveMEPSystemId (const GS::ObjectState& data, std::optional<API_AttributeIndex>& mepSystem)
{
    const GS::ObjectState* mepSystemId = data.Get ("mepSystemId");
    if (mepSystemId == nullptr) {
        return true;
    }
    const API_AttributeIndex index = GetAttributeIndexFromGuid (API_MEPSystemID, GetGuidFromObjectState (*mepSystemId));
    if (index == ACAPI_CreateAttributeIndex (-1)) {
        return false;
    }
    mepSystem = index;
    return true;
}

// The shape, width and MEP system are on every port, the height on ventilation and cable carrier
// ports, the diameter on piping ports.
template <typename PortModifierT>
static void ApplyMEPPortDefaultBase (PortModifierT& modifier, const GS::ObjectState* portData, const std::optional<API_AttributeIndex>& mepSystem)
{
    if (mepSystem.has_value ()) {
        modifier.SetMEPSystem (mepSystem.value ());
    }
    if (portData == nullptr) {
        return;
    }
    GS::UniString shapeStr;
    if (portData->Get ("shape", shapeStr)) {
        const std::optional<ConnectorShape> shape = ConnectorShapeFromString (shapeStr);
        if (shape.has_value ()) {
            modifier.SetShape (shape.value ());
        }
    }
    double width = 0.0;
    if (portData->Get ("width", width)) {
        modifier.SetWidth (width);
    }
}

// The domain of a port of a terminal, accessory, fitting or equipment default. GetDomainOfPort fails for
// the ports of some piping library parts, so the port list (Archicad 30) and the typed getters are asked too.
static std::optional<Domain> GetDomainOfMEPPortDefault (const ACAPI::MEP::ElementDefault& elemDefault, uint32_t portIndex)
{
    ACAPI::Result<Domain> portDomain = elemDefault.GetDomainOfPort (portIndex);
    if (portDomain.IsOk ()) {
        return portDomain.Unwrap ();
    }
#ifdef ServerMainVers_3000
    const std::vector<PortDefaultBase> portDefaults = elemDefault.GetPortDefaults ();
    if (portIndex < portDefaults.size ()) {
        return portDefaults[portIndex].GetDomain ();
    }
#endif
    if (elemDefault.GetVentilationPortDefault (portIndex).IsOk ()) {
        return Domain::Ventilation;
    }
    if (elemDefault.GetPipingPortDefault (portIndex).IsOk ()) {
        return Domain::Piping;
    }
    if (elemDefault.GetCableCarrierPortDefault (portIndex).IsOk ()) {
        return Domain::CableCarrier;
    }
    return std::nullopt;
}

#ifdef ServerMainVers_3000
static std::vector<VentilationPortDefault> GetMEPPortDefaultList (const ACAPI::MEP::ElementDefault& elemDefault, const VentilationPortDefault*)
{
    return elemDefault.GetVentilationPortDefaults ();
}

static std::vector<PipingPortDefault> GetMEPPortDefaultList (const ACAPI::MEP::ElementDefault& elemDefault, const PipingPortDefault*)
{
    return elemDefault.GetPipingPortDefaults ();
}

static std::vector<CableCarrierPortDefault> GetMEPPortDefaultList (const ACAPI::MEP::ElementDefault& elemDefault, const CableCarrierPortDefault*)
{
    return elemDefault.GetCableCarrierPortDefaults ();
}
#endif

// Modifies a port of the given type. When the single port getter fails, Archicad 30 finds the port in the
// list of the ports of its domain, where only the ports of the same domain come before it.
template <typename PortDefaultT, typename ModifierFuncT>
static bool ModifyMEPPortDefault (ACAPI::Result<PortDefaultT> portDefault, const ACAPI::MEP::ElementDefault& elemDefault, uint32_t portIndex, Domain domain, const ModifierFuncT& modifierFunc)
{
    if (portDefault.IsOk ()) {
        return portDefault->Modify (modifierFunc).IsOk ();
    }
#ifdef ServerMainVers_3000
    const std::vector<PortDefaultBase> portDefaults = elemDefault.GetPortDefaults ();
    if (portIndex >= portDefaults.size () || portDefaults[portIndex].GetDomain () != domain) {
        return false;
    }
    size_t indexInDomain = 0;
    for (uint32_t i = 0; i < portIndex; ++i) {
        if (portDefaults[i].GetDomain () == domain) {
            ++indexInDomain;
        }
    }
    std::vector<PortDefaultT> domainPortDefaults = GetMEPPortDefaultList (elemDefault, static_cast<const PortDefaultT*> (nullptr));
    if (indexInDomain >= domainPortDefaults.size ()) {
        return false;
    }
    return domainPortDefaults[indexInDomain].Modify (modifierFunc).IsOk ();
#else
    (void) elemDefault;
    (void) portIndex;
    (void) domain;
    return false;
#endif
}

// Changes one port of a terminal, accessory, fitting or equipment default before it is placed.
// portData may be nullptr when only the MEP system is set. Returns an error message, or an empty string.
static GS::UniString ApplyMEPPortDefault (const ACAPI::MEP::ElementDefault& elemDefault, uint32_t portIndex, const GS::ObjectState* portData, const std::optional<API_AttributeIndex>& mepSystem)
{
    const std::optional<Domain> portDomain = GetDomainOfMEPPortDefault (elemDefault, portIndex);
    if (!portDomain.has_value ()) {
        return GS::UniString::Printf ("The domain of port %u could not be found.", portIndex);
    }

    const bool hasHeight = portData != nullptr && portData->Contains ("height");
    const bool hasDiameter = portData != nullptr && portData->Contains ("diameter");
    double height = 0.0;
    double diameter = 0.0;
    if (portData != nullptr) {
        portData->Get ("height", height);
        portData->Get ("diameter", diameter);
    }

    bool modified = false;
    switch (portDomain.value ()) {
        case Domain::Ventilation: {
            if (hasDiameter) {
                return GS::UniString::Printf ("Port %u is a ventilation port, 'diameter' is only for piping ports.", portIndex);
            }
            modified = ModifyMEPPortDefault (elemDefault.GetVentilationPortDefault (portIndex), elemDefault, portIndex, Domain::Ventilation, [&](VentilationPortDefault::Modifier& modifier) {
                ApplyMEPPortDefaultBase (modifier, portData, mepSystem);
                if (hasHeight) {
                    modifier.SetHeight (height);
                }
            });
            break;
        }
        case Domain::Piping: {
            if (hasHeight) {
                return GS::UniString::Printf ("Port %u is a piping port, use 'diameter' instead of 'height'.", portIndex);
            }
            modified = ModifyMEPPortDefault (elemDefault.GetPipingPortDefault (portIndex), elemDefault, portIndex, Domain::Piping, [&](PipingPortDefault::Modifier& modifier) {
                ApplyMEPPortDefaultBase (modifier, portData, mepSystem);
                if (hasDiameter) {
                    modifier.SetDiameter (diameter);
                }
            });
            break;
        }
        case Domain::CableCarrier: {
            if (hasDiameter) {
                return GS::UniString::Printf ("Port %u is a cable carrier port, 'diameter' is only for piping ports.", portIndex);
            }
            modified = ModifyMEPPortDefault (elemDefault.GetCableCarrierPortDefault (portIndex), elemDefault, portIndex, Domain::CableCarrier, [&](CableCarrierPortDefault::Modifier& modifier) {
                ApplyMEPPortDefaultBase (modifier, portData, mepSystem);
                if (hasHeight) {
                    modifier.SetHeight (height);
                }
            });
            break;
        }
    }
    if (!modified) {
        return GS::UniString::Printf ("Failed to change port %u.", portIndex);
    }
    return GS::UniString ();
}

// Applies the optional 'libraryPartId', 'xSize', 'ySize', 'mepSystemId' and 'ports' of a CreateMEPElements
// item to the default before it is placed. The library part comes first, because it brings its own ports.
// Only the in-memory default is changed, not the tool's settings. Returns the error of the item, if any.
template <typename DefaultT>
static GS::Optional<GS::ObjectState> ApplyMEPElementData (DefaultT& elemDefault, const GS::ObjectState& elementData, const std::optional<Domain>& domain)
{
    const GS::ObjectState* libraryPartId = elementData.Get ("libraryPartId");
    const bool hasXSize = elementData.Contains ("xSize");
    const bool hasYSize = elementData.Contains ("ySize");
#ifndef ServerMainVers_3000
    if (hasXSize || hasYSize) {
        return CreateErrorResponse (APIERR_NOTSUPPORTED, "'xSize' and 'ySize' require Archicad 30 or newer; nothing was placed.");
    }
#endif
    if (libraryPartId != nullptr || hasXSize || hasYSize) {
        ACAPI::Result<void> result = elemDefault.Modify ([&](ACAPI::MEP::ElementDefault::Modifier& modifier) -> ACAPI::Result<void> {
            if (libraryPartId != nullptr) {
                modifier.SetObjectId (GetGuidFromObjectState (*libraryPartId));
            }
#ifdef ServerMainVers_3000
            double size = 0.0;
            if (elementData.Get ("xSize", size)) {
                ACAPI::Result<void> sizeResult = modifier.SetObjectXSize (size);
                if (sizeResult.IsErr ()) {
                    return sizeResult;
                }
            }
            if (elementData.Get ("ySize", size)) {
                ACAPI::Result<void> sizeResult = modifier.SetObjectYSize (size);
                if (sizeResult.IsErr ()) {
                    return sizeResult;
                }
            }
#endif
            return ACAPI::Ok ();
        });
        if (result.IsErr ()) {
            return CreateErrorResponse (result.UnwrapErr ().kind, "Failed to set the library part or the size; nothing was placed.");
        }
        // Archicad keeps the old library part when the given one does not exist.
        if (libraryPartId != nullptr && elemDefault.GetObjectId () != GetGuidFromObjectState (*libraryPartId)) {
            return CreateErrorResponse (APIERR_BADID, "The library part given in 'libraryPartId' was not found; nothing was placed.");
        }
    }

    std::optional<API_AttributeIndex> mepSystem;
    if (!ResolveMEPSystemId (elementData, mepSystem)) {
        return CreateErrorResponse (APIERR_BADID, "The 'mepSystemId' is not an MEP system attribute; nothing was placed.");
    }
    const uint32_t portCount = elemDefault.GetPortCount ();
    if (mepSystem.has_value ()) {
        for (uint32_t portIndex = 0; portIndex < portCount; ++portIndex) {
            const std::optional<Domain> portDomain = GetDomainOfMEPPortDefault (elemDefault, portIndex);
            if (!portDomain.has_value ()) {
                return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf ("The domain of port %u could not be found, so 'mepSystemId' could not be set. Nothing was placed.", portIndex));
            }
            if (domain.has_value () && portDomain.value () != domain.value ()) {
                continue;
            }
            const GS::UniString error = ApplyMEPPortDefault (elemDefault, portIndex, nullptr, mepSystem);
            if (!error.IsEmpty ()) {
                return CreateErrorResponse (APIERR_GENERAL, error + " Nothing was placed.");
            }
        }
    }

    GS::Array<GS::ObjectState> ports;
    if (elementData.Get ("ports", ports)) {
        for (const GS::ObjectState& portData : ports) {
            Int32 portIndex = -1;
            if (!portData.Get ("portIndex", portIndex) || portIndex < 0 || static_cast<uint32_t> (portIndex) >= portCount) {
                return CreateErrorResponse (APIERR_BADINDEX, GS::UniString::Printf ("Invalid 'portIndex': the library part has %u ports, numbered from 0. Nothing was placed.", portCount));
            }
            GS::UniString shapeStr;
            if (portData.Get ("shape", shapeStr) && !ConnectorShapeFromString (shapeStr).has_value ()) {
                return CreateErrorResponse (APIERR_BADPARS, "Invalid 'shape' value; nothing was placed.");
            }
            std::optional<API_AttributeIndex> portMepSystem;
            if (!ResolveMEPSystemId (portData, portMepSystem)) {
                return CreateErrorResponse (APIERR_BADID, "The 'mepSystemId' of a port is not an MEP system attribute; nothing was placed.");
            }
            const GS::UniString error = ApplyMEPPortDefault (elemDefault, static_cast<uint32_t> (portIndex), &portData, portMepSystem);
            if (!error.IsEmpty ()) {
                return CreateErrorResponse (APIERR_BADPARS, error + " Nothing was placed.");
            }
        }
    }
    return {};
}

// Places a terminal, accessory, fitting or equipment from its default, after applying the optional
// fields and 'defaults' of the CreateMEPElements item, and moves it to the 'floorIndex' home story when
// given. Returns the element id or the error of the item.
template <typename DefaultT>
static GS::ObjectState PlaceMEPElementFromDefault (ACAPI::Result<DefaultT>& elemDefault, const GS::ObjectState& elementData, const std::optional<Domain>& domain, const GS::ObjectState* defaults, const API_Coord3D& coordinate, const Orientation& orientation, const std::optional<short>& floorIndex)
{
    if (elemDefault.IsErr ()) {
        return CreateErrorResponse (elemDefault.UnwrapErr ().kind, "Failed to place the MEP element." + MEPDomainUnavailableNote ());
    }
    const GS::Optional<GS::ObjectState> dataError = ApplyMEPElementData (*elemDefault, elementData, domain);
    if (dataError.HasValue ()) {
        return dataError.Get ();
    }
    if (defaults != nullptr) {
        ACAPI::Result<void> defaultsResult = ApplyMEPElementDefaults (*elemDefault, *defaults);
        if (defaultsResult.IsErr ()) {
            return CreateErrorResponse (defaultsResult.UnwrapErr ().kind, "Failed to apply the 'defaults' parameter; nothing was placed.");
        }
    }
    ACAPI::Result<ACAPI::MEP::UniqueID> newElementId = elemDefault->Place (coordinate, orientation);
    if (newElementId.IsErr ()) {
        return CreateErrorResponse (newElementId.UnwrapErr ().kind, "Failed to place the MEP element." + MEPDomainUnavailableNote ());
    }
    const ACAPI::MEP::UniqueID placedId = newElementId.Unwrap ();
    if (floorIndex.has_value ()) {
        const std::optional<HomeStoryError> floorError = SetHomeStoryOfMEPElement (placedId, false, floorIndex.value ());
        if (floorError.has_value ()) {
            return CreatePlacedButHomeStoryErrorResponse (placedId, floorError.value ());
        }
    }
    return CreateElementIdObjectState (MEPUniqueIDToAPIGuid (placedId));
}

// The getters of the MEP element parts used by GetMEPElementDetails could not be checked against the
// DevKit when they were added, so these helpers accept a plain value, an ACAPI::Result or a
// std::optional of it. A value that cannot be read is left out of the response.
template <typename T>
static std::optional<T> ToOptional (const T& value)
{
    return value;
}

template <typename T>
static std::optional<T> ToOptional (const std::optional<T>& value)
{
    return value;
}

template <typename T>
static std::optional<T> ToOptional (ACAPI::Result<T>&& result)
{
    if (result.IsErr ()) {
        return std::nullopt;
    }
    return result.Unwrap ();
}

template <typename Value>
static void AddNumberIfAvailable (GS::ObjectState& os, const char* name, Value&& value)
{
    const auto number = ToOptional (std::forward<Value> (value));
    if (number.has_value ()) {
        os.Add (name, static_cast<double> (number.value ()));
    }
}

template <typename Value>
static void AddBoolIfAvailable (GS::ObjectState& os, const char* name, Value&& value)
{
    const auto boolValue = ToOptional (std::forward<Value> (value));
    if (boolValue.has_value ()) {
        os.Add (name, static_cast<bool> (boolValue.value ()));
    }
}

template <typename Value>
static void AddElementIdIfAvailable (GS::ObjectState& os, const char* name, Value&& value)
{
    const auto id = ToOptional (std::forward<Value> (value));
    if (id.has_value ()) {
        os.Add (name, CreateGuidObjectState (MEPUniqueIDToAPIGuid (id.value ())));
    }
}

template <typename Value>
static void AddGuidIfAvailable (GS::ObjectState& os, const char* name, Value&& value)
{
    const auto id = ToOptional (std::forward<Value> (value));
    if (id.has_value ()) {
        os.Add (name, APIGuidToString (MEPUniqueIDToAPIGuid (id.value ())));
    }
}

// An MEPOrientation output, the shape ModifyMEPElements takes as orientation.
static GS::ObjectState CreateMEPOrientationObjectState (const Orientation& orientation)
{
    GS::ObjectState orientationOs;
    orientationOs.Add ("direction", Create3DCoordinateObjectState (API_Coord3D { orientation.direction.x, orientation.direction.y, orientation.direction.z }));
    orientationOs.Add ("rotation", Create3DCoordinateObjectState (API_Coord3D { orientation.rotation.x, orientation.rotation.y, orientation.rotation.z }));
    return orientationOs;
}

// The polyline of a flexible segment goes over JSON as its parts in order: {"type": "Line", "begin",
// "end"} or {"type": "Spline", "controlPoints"} (FlexibleSegmentPolyline of MEPTypes.hpp).
static void AddFlexibleSegmentPolyline (GS::ObjectState& os, const char* fieldName, const FlexibleSegmentPolyline& polyline)
{
    const auto& parts = os.AddList<GS::ObjectState> (fieldName);
    for (const auto& part : polyline) {
        GS::ObjectState partOs;
        if (std::holds_alternative<FlexibleSegmentPolylineLinePart> (part)) {
            const FlexibleSegmentPolylineLinePart& line = std::get<FlexibleSegmentPolylineLinePart> (part);
            partOs.Add ("type", GS::UniString ("Line"));
            partOs.Add ("begin", Create3DCoordinateObjectState (line.begin));
            partOs.Add ("end", Create3DCoordinateObjectState (line.end));
        } else {
            const FlexibleSegmentPolylineSplinePart& spline = std::get<FlexibleSegmentPolylineSplinePart> (part);
            partOs.Add ("type", GS::UniString ("Spline"));
            const auto& controlPoints = partOs.AddList<GS::ObjectState> ("controlPoints");
            for (const API_Coord3D& controlPoint : spline.controlPoints) {
                controlPoints (Create3DCoordinateObjectState (controlPoint));
            }
        }
        parts (partOs);
    }
}

// Reads the polyline of a flexible segment from its JSON parts; std::nullopt with the reason when a
// part is not valid. Archicad checks that the parts alternate and connect.
static std::optional<FlexibleSegmentPolyline> GetFlexibleSegmentPolyline (const GS::Array<GS::ObjectState>& parts, GS::UniString& error)
{
    if (parts.IsEmpty ()) {
        error = "The 'polyline' parameter must contain at least one part.";
        return std::nullopt;
    }
    FlexibleSegmentPolyline polyline;
    for (const GS::ObjectState& part : parts) {
        GS::UniString type;
        part.Get ("type", type);
        if (type == "Line") {
            const GS::ObjectState* begin = part.Get ("begin");
            const GS::ObjectState* end = part.Get ("end");
            if (begin == nullptr || end == nullptr) {
                error = "A 'Line' part of 'polyline' needs 'begin' and 'end'.";
                return std::nullopt;
            }
            polyline.push_back (FlexibleSegmentPolylineLinePart { Get3DCoordinateFromObjectState (*begin), Get3DCoordinateFromObjectState (*end) });
        } else if (type == "Spline") {
            GS::Array<GS::ObjectState> controlPointsData;
            if (!part.Get ("controlPoints", controlPointsData) || controlPointsData.IsEmpty ()) {
                error = "A 'Spline' part of 'polyline' needs 'controlPoints'.";
                return std::nullopt;
            }
            FlexibleSegmentPolylineSplinePart spline;
            for (const GS::ObjectState& controlPoint : controlPointsData) {
                spline.controlPoints.push_back (Get3DCoordinateFromObjectState (controlPoint));
            }
            polyline.push_back (spline);
        } else {
            error = "The 'type' of a part of 'polyline' must be 'Line' or 'Spline'.";
            return std::nullopt;
        }
    }
    return polyline;
}

// The optional direction vector at one end of a polyline flexible segment.
static std::optional<API_Vector3D> GetOptionalMEPVector (const GS::ObjectState& data, const char* fieldName)
{
    const GS::ObjectState* vectorOs = data.Get (fieldName);
    if (vectorOs == nullptr) {
        return std::nullopt;
    }
    const API_Coord3D vector = Get3DCoordinateFromObjectState (*vectorOs);
    return API_Vector3D { vector.x, vector.y, vector.z };
}

// The details of one port of an MEP element, as GetMEPPorts returns them.
static GS::ObjectState CreateMEPPortDetails (const ACAPI::MEP::UniqueID& portId, const Port& port)
{
    GS::ObjectState portOs;
    portOs.Add ("portId", APIGuidToString (MEPUniqueIDToAPIGuid (portId)));
    portOs.Add ("mepElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (port.GetMEPElementId ())));
    portOs.Add ("name", port.GetName ());
    portOs.Add ("position", Create3DCoordinateObjectState (port.GetPosition ()));
    const Orientation orientation = port.GetOrientation ();
    portOs.Add ("direction", Create3DCoordinateObjectState (API_Coord3D { orientation.direction.x, orientation.direction.y, orientation.direction.z }));
    portOs.Add ("shape", ConnectorShapeToString (port.GetShape ()));
    portOs.Add ("width", port.GetWidth ());
    portOs.Add ("height", port.GetHeight ());
    const Domain portDomain = port.GetDomain ();
    portOs.Add ("domain", DomainToString (portDomain));
    portOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (port.GetMEPSystem ()));
    portOs.Add ("isPhysicallyConnected", port.IsPhysicallyConnected ());
#ifdef ServerMainVers_3000
    AddMEPEnumName (portOs, "connectionStyle", ConnectionStyleNames, port.GetConnectionStyle ());
#endif

    // The settings of the domain specific port classes. Cable carrier ports have none.
    if (portDomain == Domain::Piping) {
        ACAPI::Result<PipingPort> pipingPort = PipingPort::Get (portId);
        if (pipingPort.IsOk ()) {
            AddMEPEnumName (portOs, "flowDirection", FlowDirectionNames, pipingPort->GetFlowDirection ());
#ifdef ServerMainVers_3000
            portOs.Add ("nominalSize", pipingPort->GetNominalSize ());
#endif
            AddNumberIfAvailable (portOs, "outerDiameter", pipingPort->GetOuterDiameter ());
            AddNumberIfAvailable (portOs, "wallThickness", pipingPort->GetWallThickness ());
#ifdef ServerMainVers_3000
            AddNumberIfAvailable (portOs, "flangeSize", pipingPort->GetFlangeSize ());
#endif
        }
    } else if (portDomain == Domain::Ventilation) {
        ACAPI::Result<VentilationPort> ventilationPort = VentilationPort::Get (portId);
        if (ventilationPort.IsOk ()) {
            AddMEPEnumName (portOs, "flowDirection", FlowDirectionNames, ventilationPort->GetFlowDirection ());
            AddNumberIfAvailable (portOs, "wallThickness", ventilationPort->GetWallThickness ());
#ifdef ServerMainVers_3000
            AddNumberIfAvailable (portOs, "flangeSize", ventilationPort->GetFlangeSize ());
#endif
        }
    }

    const std::optional<ACAPI::MEP::UniqueID> connectedPortId = port.GetConnectedPortId ();
    if (connectedPortId.has_value ()) {
        portOs.Add ("connectedPortId", APIGuidToString (MEPUniqueIDToAPIGuid (connectedPortId.value ())));
    }
    const std::optional<ACAPI::MEP::UniqueID> connectedElementId = port.GetConnectedMEPElementId ();
    if (connectedElementId.has_value ()) {
        portOs.Add ("connectedElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (connectedElementId.value ())));
    }
    return portOs;
}

static std::optional<API_Coord3D> GetMEPRoutingNodePosition (const ACAPI::MEP::UniqueID& nodeId)
{
    ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
    if (node.IsErr ()) {
        return std::nullopt;
    }
    return node->GetPosition ();
}

static API_Coord3D GetNormalizedMEPVector (const API_Coord3D& vector, const API_Coord3D& fallback)
{
    const double length = std::sqrt (vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
    if (length < 1e-9) {
        return fallback;
    }
    return API_Coord3D { vector.x / length, vector.y / length, vector.z / length };
}

// The unit vector from a to b, the zero vector when they are the same point.
static API_Coord3D GetMEPUnitVector (const API_Coord3D& a, const API_Coord3D& b)
{
    return GetNormalizedMEPVector (API_Coord3D { b.x - a.x, b.y - a.y, b.z - a.z }, API_Coord3D { 0.0, 0.0, 0.0 });
}

// The way the route runs at a node, for ordering the ends of its elbows and transitions: the sum of the
// unit vectors of the segment coming in and the segment going out (only one of them at an end node).
static API_Coord3D GetMEPRouteDirectionAtNode (const RoutingNode& node)
{
    API_Coord3D direction { 0.0, 0.0, 0.0 };
    const API_Coord3D position = node.GetPosition ();
    const auto addSegment = [&] (const std::optional<ACAPI::MEP::UniqueID>& segmentId, bool incoming) {
        if (!segmentId.has_value ()) {
            return;
        }
        ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId.value ());
        if (segment.IsErr ()) {
            return;
        }
        const std::optional<API_Coord3D> otherEnd = GetMEPRoutingNodePosition (incoming ? segment->GetBeginNodeId () : segment->GetEndNodeId ());
        if (!otherEnd.has_value ()) {
            return;
        }
        const API_Coord3D unit = incoming ? GetMEPUnitVector (otherEnd.value (), position) : GetMEPUnitVector (position, otherEnd.value ());
        direction.x += unit.x;
        direction.y += unit.y;
        direction.z += unit.z;
    };
    addSegment (node.GetIncomingSegmentId (), true);
    addSegment (node.GetOutgoingSegmentId (), false);
    return direction;
}

// A rigid segment, elbow or transition of a route (MEPRoutePart): its id and the centres of its two drawn
// ends, which are the positions of its two ports, the one towards the start of the route first. Which
// one that is comes from alongRoute, the way the route runs at the part. The ends are left out when the
// part does not have exactly two ports or the way the route runs cannot be told.
static GS::ObjectState CreateMEPRoutePartDetails (const ACAPI::MEP::UniqueID& partId, const API_Coord3D& alongRoute)
{
    GS::ObjectState partOs = CreateIdObjectState ("elementId", MEPUniqueIDToAPIGuid (partId));
    ACAPI::Result<Element> part = Element::Get (partId);
    if (part.IsErr ()) {
        return partOs;
    }
    std::vector<API_Coord3D> portPositions;
    for (const ACAPI::MEP::UniqueID& portId : part->GetPortIDs ()) {
        ACAPI::Result<Port> port = Port::Get (portId);
        if (port.IsOk ()) {
            portPositions.push_back (port->GetPosition ());
        }
    }
    if (portPositions.size () != 2) {
        return partOs;
    }
    const auto distanceAlongRoute = [&] (const API_Coord3D& point) {
        return point.x * alongRoute.x + point.y * alongRoute.y + point.z * alongRoute.z;
    };
    const double difference = distanceAlongRoute (portPositions[1]) - distanceAlongRoute (portPositions[0]);
    if (std::fabs (difference) < 1e-9) {
        return partOs;
    }
    if (difference < 0.0) {
        std::swap (portPositions[0], portPositions[1]);
    }
    partOs.Add ("beginPosition", Create3DCoordinateObjectState (portPositions[0]));
    partOs.Add ("endPosition", Create3DCoordinateObjectState (portPositions[1]));
    return partOs;
}

// The details of a routing segment (MEPRoutingSegmentDetails), as GetMEPRoutingElements lists them under
// the segments of its routing element.
static GS::ObjectState CreateMEPRoutingSegmentDetails (const ACAPI::MEP::UniqueID& segmentId, const RoutingSegment& segment)
{
    GS::ObjectState segmentOs;
    segmentOs.Add ("elementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (segmentId)));
    segmentOs.Add ("routingElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (segment.GetRoutingElementId ())));
    segmentOs.Add ("crossSectionWidth", segment.GetCrossSectionWidth ());
    segmentOs.Add ("crossSectionHeight", segment.GetCrossSectionHeight ());
    segmentOs.Add ("crossSectionShape", ConnectorShapeToString (segment.GetCrossSectionShape ()));
    ACAPI::Result<uint32_t> referenceId = segment.GetCrossSectionReferenceId ();
    if (referenceId.IsOk ()) {
        segmentOs.Add ("crossSectionReferenceId", static_cast<Int32> (referenceId.Unwrap ()));
    }
    segmentOs.Add ("preferenceTableId", segment.GetPreferenceTableId ().GetGuid ().ToUniString ());
    segmentOs.Add ("beginNodeId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (segment.GetBeginNodeId ())));
    segmentOs.Add ("endNodeId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (segment.GetEndNodeId ())));
    segmentOs.Add ("anchor", AnchorIdToString (segment.GetAnchor ()));
    segmentOs.Add ("referenceLineOffsetX", segment.GetReferenceLineOffsetX ());
    segmentOs.Add ("referenceLineOffsetY", segment.GetReferenceLineOffsetY ());
    segmentOs.Add ("wallThickness", segment.GetWallThickness ());
    const std::optional<double> flangeSize = segment.GetFlangeSize ();
    if (flangeSize.has_value ()) {
        segmentOs.Add ("flangeSize", flangeSize.value ());
    }
    AddMEPEnumName (segmentOs, "connectionStyle", ConnectionStyleNames, segment.GetConnectionStyle ());
    // Read from the rigid segments, which carry the geometry: the segment's rigid segment
    // defaults did not report a thickness set by ModifyMEPRoutingElements.
    std::optional<double> insulationThickness;
    const std::optional<API_Coord3D> beginNodePosition = GetMEPRoutingNodePosition (segment.GetBeginNodeId ());
    const std::optional<API_Coord3D> endNodePosition = GetMEPRoutingNodePosition (segment.GetEndNodeId ());
    const API_Coord3D alongSegment = beginNodePosition.has_value () && endNodePosition.has_value () ?
        GetMEPUnitVector (beginNodePosition.value (), endNodePosition.value ()) : API_Coord3D { 0.0, 0.0, 0.0 };
    const auto& rigidSegments = segmentOs.AddList<GS::ObjectState> ("rigidSegments");
    for (const ACAPI::MEP::UniqueID& rigidSegmentId : segment.GetRigidSegmentIds ()) {
        rigidSegments (CreateMEPRoutePartDetails (rigidSegmentId, alongSegment));
        ACAPI::Result<RigidSegment> rigidSegment = RigidSegment::Get (rigidSegmentId);
        if (!insulationThickness.has_value () && rigidSegment.IsOk ()) {
            insulationThickness = rigidSegment->GetInsulationThickness ();
        }
    }
    if (insulationThickness.has_value ()) {
        segmentOs.Add ("insulationThickness", insulationThickness.value ());
    }
    return segmentOs;
}

// The details of a routing node (MEPRoutingNodeDetails), as GetMEPRoutingElements lists them under the
// nodes of its routing element.
static GS::ObjectState CreateMEPRoutingNodeDetails (const ACAPI::MEP::UniqueID& nodeId, const RoutingNode& node)
{
    GS::ObjectState nodeOs;
    nodeOs.Add ("elementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (nodeId)));
    nodeOs.Add ("routingElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (node.GetRoutingElementId ())));
    nodeOs.Add ("position", Create3DCoordinateObjectState (node.GetPosition ()));
    const std::optional<ACAPI::MEP::UniqueID> incomingSegmentId = node.GetIncomingSegmentId ();
    if (incomingSegmentId.has_value ()) {
        nodeOs.Add ("incomingSegmentId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (incomingSegmentId.value ())));
    }
    const std::optional<ACAPI::MEP::UniqueID> outgoingSegmentId = node.GetOutgoingSegmentId ();
    if (outgoingSegmentId.has_value ()) {
        nodeOs.Add ("outgoingSegmentId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (outgoingSegmentId.value ())));
    }
    AddMEPEnumName (nodeOs, "preferredTransitionPlacement", PreferredTransitionPlacementNames, node.GetPreferredTransitionPlacement ());
    const API_Coord3D alongRoute = GetMEPRouteDirectionAtNode (node);
    const auto& elbows = nodeOs.AddList<GS::ObjectState> ("elbows");
#ifdef ServerMainVers_2900
    for (const ACAPI::MEP::UniqueID& elbowId : node.GetElbowIds ()) {
#else
    // Archicad 28 calls the elbows bends (RoutingNode::GetBendIds).
    for (const ACAPI::MEP::UniqueID& elbowId : node.GetBendIds ()) {
#endif
        elbows (CreateMEPRoutePartDetails (elbowId, alongRoute));
    }
    const auto& transitions = nodeOs.AddList<GS::ObjectState> ("transitions");
    for (const ACAPI::MEP::UniqueID& transitionId : node.GetTransitionIds ()) {
        transitions (CreateMEPRoutePartDetails (transitionId, alongRoute));
    }
    return nodeOs;
}

// The details of a routing element (MEPRoutingElementDetails), as GetMEPRoutingElements returns them.
static GS::ObjectState CreateMEPRoutingElementDetails (const API_Guid& elemGuid, RoutingElement& routingElement)
{
    GS::ObjectState routingElementOs;
    routingElementOs.Add ("domain", DomainToString (routingElement.GetDomain ()));
    routingElementOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (routingElement.GetMEPSystem ()));
    API_Element routingElementHead = {};
    routingElementHead.header.guid = elemGuid;
    if (ACAPI_Element_Get (&routingElementHead) == NoError) {
        routingElementOs.Add ("floorIndex", static_cast<Int32> (routingElementHead.header.floorInd));
    }
    routingElementOs.Add ("offsetFromHomeStory", routingElement.GetOffsetFromHomeStory ());
    ACAPI::Result<ACAPI::MEP::UniqueID> branchPreferenceTableId = routingElement.GetBranchPreferenceTableId ();
    if (branchPreferenceTableId.IsOk ()) {
        routingElementOs.Add ("branchPreferenceTableId", branchPreferenceTableId.Unwrap ().GetGuid ().ToUniString ());
    }
    const std::optional<ACAPI::MEP::UniqueID> portIdAtRouteBegin = routingElement.GetLogicallyConnectedPortIdAtRouteBegin ();
    if (portIdAtRouteBegin.has_value ()) {
        routingElementOs.Add ("logicallyConnectedPortIdAtRouteBegin", APIGuidToString (MEPUniqueIDToAPIGuid (portIdAtRouteBegin.value ())));
    }
    const std::optional<ACAPI::MEP::UniqueID> portIdAtRouteEnd = routingElement.GetLogicallyConnectedPortIdAtRouteEnd ();
    if (portIdAtRouteEnd.has_value ()) {
        routingElementOs.Add ("logicallyConnectedPortIdAtRouteEnd", APIGuidToString (MEPUniqueIDToAPIGuid (portIdAtRouteEnd.value ())));
    }
#ifdef ServerMainVers_2900
    AddMEPEnumName (routingElementOs, "cutPlanePosition", CutPlanePositionNames, routingElement.GetCutPlanePosition ());
    AddMEPEnumName (routingElementOs, "floorPlanDisplayOption", FloorPlanDisplayOptionNames, routingElement.GetFloorPlanDisplayOption ());
    AddMEPEnumName (routingElementOs, "showProjection", ShowProjectionNames, routingElement.GetShowProjection ());
    AddMEPEnumName (routingElementOs, "onStoryVisibility", OnStoryVisibilityNames, routingElement.GetOnStoryVisibility ());
#endif

    const auto& polyline = routingElementOs.AddList<GS::ObjectState> ("polyline");
    for (const API_Coord3D& coordinate : routingElement.GetPolyLine ()) {
        polyline (Create3DCoordinateObjectState (coordinate));
    }

    const auto& segments = routingElementOs.AddList<GS::ObjectState> ("segments");
    for (const ACAPI::MEP::UniqueID& segmentId : routingElement.GetRoutingSegmentIds ()) {
        ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
        if (segment.IsErr ()) {
            continue;
        }
        segments (CreateMEPRoutingSegmentDetails (segmentId, *segment));
    }

    std::vector<API_Coord3D> nodePositions;
    const auto& nodes = routingElementOs.AddList<GS::ObjectState> ("nodes");
    for (const ACAPI::MEP::UniqueID& nodeId : routingElement.GetRoutingNodeIds ()) {
        ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
        if (node.IsErr ()) {
            continue;
        }
        nodes (CreateMEPRoutingNodeDetails (nodeId, *node));
        nodePositions.push_back (node->GetPosition ());
    }

    // The node positions with the key ModifyMEPRoutingElements writes them with, in the same
    // order of the nodes, so they can be sent back.
    const auto& nodePositionList = routingElementOs.AddList<GS::ObjectState> ("nodePositions");
    for (const API_Coord3D& nodePosition : nodePositions) {
        nodePositionList (Create3DCoordinateObjectState (nodePosition));
    }

    return routingElementOs;
}

#endif

GS::UniString GetMEPElementTypeNameOfClassId (const API_Guid& classId)
{
#ifdef ServerMainVers_2800
    return GetMEPElementTypeName (classId);
#else
    UNUSED_PARAMETER (classId);
    return GS::UniString ();
#endif
}

GetMEPElementsCommand::GetMEPElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPElementsCommand::GetName () const
{
    return "GetMEPElements";
}

GS::Optional<GS::UniString> GetMEPElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "Optional filter for the MEP element types.",
                "items": {
                    "$ref": "#/MEPElementType"
                }
            },
            "domains": {
                "type": "array",
                "description": "Optional filter for the MEP domains.",
                "items": {
                    "$ref": "#/MEPDomain"
                }
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetMEPElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "description": "The MEP elements.",
                "items": {
                    "$ref": "#/MEPElement"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState GetMEPElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);
    GS::Array<GS::UniString> domains;
    parameters.Get ("domains", domains);

    GS::Array<API_Guid> elemList;
    ACAPI_Element_GetElemList (API_ExternalElemID, &elemList);
#ifdef ServerMainVers_3000
    // Electrical elements are only listed when asked for by their classID.
    for (const API_Guid& classId : { ElectricalPanelID, ElectricalDeviceID }) {
        GS::Array<API_Guid> electricalElemList;
        ACAPI_Element_GetElemList (API_ElemType (classId), &electricalElemList);
        for (const API_Guid& elemGuid : electricalElemList) {
            if (!elemList.Contains (elemGuid)) {
                elemList.Push (elemGuid);
            }
        }
    }
#endif
    // The MEP elements the MEP API knows of, in case some of them are not in the lists above.
    GS::HashSet<API_Guid> listedGuids;
    for (const API_Guid& elemGuid : elemList) {
        listedGuids.Add (elemGuid);
    }
    for (const API_Guid& elemGuid : CollectAllMEPElements ()) {
        if (!listedGuids.Contains (elemGuid)) {
            listedGuids.Add (elemGuid);
            elemList.Push (elemGuid);
        }
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    for (const API_Guid& elemGuid : elemList) {
        API_Elem_Head header = {};
        header.guid = elemGuid;
        if (ACAPI_Element_GetHeader (&header) != NoError) {
            continue;
        }

        const GS::UniString typeName = GetMEPElementTypeName (header.type.classID);
        if (typeName.IsEmpty ()) {
            continue;
        }
        const GS::UniString domainName = GetMEPElementDomainName (header.type.classID);

        if (!elementTypes.IsEmpty () && !elementTypes.Contains (typeName)) {
            continue;
        }
        if (!domains.IsEmpty () && !domains.Contains (domainName)) {
            continue;
        }

        GS::ObjectState element;
        element.Add ("elementId", CreateGuidObjectState (elemGuid));
        element.Add ("type", typeName);
        element.Add ("domain", domainName);
#ifndef ServerMainVers_2900
        // Archicad 29 removed GetLocalizedElemTypeName.
        element.Add ("localizedTypeName", GetLocalizedElemTypeName (header.type.classID));
#endif
        elements (element);
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

GetMEPRoutingElementsCommand::GetMEPRoutingElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPRoutingElementsCommand::GetName () const
{
    return "GetMEPRoutingElements";
}

GS::Optional<GS::UniString> GetMEPRoutingElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetMEPRoutingElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "routingElements": {
                "$ref": "#/MEPRoutingElementDetailsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "routingElements"
        ]
    })";
}

GS::ObjectState GetMEPRoutingElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elements' parameter.");
    }

    GS::ObjectState response;
    const auto& routingElements = response.AddList<GS::ObjectState> ("routingElements");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);

        ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (Adapter::UniqueID (elemGuid));
        if (routingElement.IsErr ()) {
            routingElements (CreateErrorResponse (routingElement.UnwrapErr ().kind, "Failed to get the routing element."));
            continue;
        }

        routingElements (CreateMEPRoutingElementDetails (elemGuid, *routingElement));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

GetMEPPortsCommand::GetMEPPortsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPPortsCommand::GetName () const
{
    return "GetMEPPorts";
}

GS::Optional<GS::UniString> GetMEPPortsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetMEPPortsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementPorts": {
                "$ref": "#/MEPElementPortsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementPorts"
        ]
    })";
}

GS::ObjectState GetMEPPortsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elements' parameter.");
    }

    GS::ObjectState response;
    const auto& elementPorts = response.AddList<GS::ObjectState> ("elementPorts");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (IsExistingNonMEPElement (elemGuid)) {
            elementPorts (CreateErrorResponse (APIERR_BADPARS, "The element is not an MEP element."));
            continue;
        }

        ACAPI::Result<Element> mepElement = Element::Get (Adapter::UniqueID (elemGuid));
        if (mepElement.IsErr ()) {
            elementPorts (CreateErrorResponse (mepElement.UnwrapErr ().kind, "Failed to get the MEP element."));
            continue;
        }
        if (!mepElement->Exists ()) {
            elementPorts (CreateErrorResponse (APIERR_BADID, "The MEP element was not found."));
            continue;
        }

        GS::ObjectState elementPortsOs;
        const auto& ports = elementPortsOs.AddList<GS::ObjectState> ("ports");

#ifdef ServerMainVers_3000
        // Archicad 30 gives the ports themselves; each knows its own id.
        for (const Port& port : mepElement->GetPorts ()) {
            if (!port.Exists ()) {
                continue;
            }
            ports (CreateMEPPortDetails (port.GetElemId (), port));
        }
#else
        for (const ACAPI::MEP::UniqueID& portId : mepElement->GetPortIDs ()) {
            ACAPI::Result<Port> port = Port::Get (portId);
            if (port.IsErr () || !port->Exists ()) {
                continue;
            }
            ports (CreateMEPPortDetails (portId, *port));
        }
#endif

        elementPorts (elementPortsOs);
    }

    return response;
#elif defined (ServerMainVers_2700)
    return GetMEPPortsOfArchicad27 (parameters);
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

#ifdef ServerMainVers_2800

// The details of an MEP element (MEPElementDetails) as GetMEPElementDetails gives them, typeName being
// its GetMEPElementTypeName, or the error response when they cannot be read.
static GS::ObjectState CreateMEPElementDetails (const API_Guid& elemGuid, const API_Guid& classId, const GS::UniString& typeName)
{
    const ACAPI::MEP::UniqueID elemId = Adapter::UniqueID (elemGuid);
    GS::ObjectState detailsOs;
    detailsOs.Add ("elementId", CreateGuidObjectState (elemGuid));
    detailsOs.Add ("type", typeName);
    detailsOs.Add ("domain", GetMEPElementDomainName (classId));

    // Only these types have data of their own in the MEP API; the routing element is covered by
    // GetMEPRoutingElements and the ports of every type by GetMEPPorts.
    if (typeName == "RigidSegment") {
        ACAPI::Result<ACAPI::MEP::RigidSegment> rigidSegment = ACAPI::MEP::RigidSegment::Get (elemId);
        if (rigidSegment.IsErr ()) {
            return CreateErrorResponse (rigidSegment.UnwrapErr ().kind, "Failed to get the rigid segment.");
        }
        AddNumberIfAvailable (detailsOs, "insulationThickness", rigidSegment->GetInsulationThickness ());
        AddElementIdIfAvailable (detailsOs, "routingSegmentId", rigidSegment->GetRoutingSegmentId ());
    } else if (typeName == "FlexibleSegment") {
        ACAPI::Result<ACAPI::MEP::FlexibleSegment> flexibleSegment = ACAPI::MEP::FlexibleSegment::Get (elemId);
        if (flexibleSegment.IsErr ()) {
            return CreateErrorResponse (flexibleSegment.UnwrapErr ().kind, "Failed to get the flexible segment.");
        }
        const auto controlPoints = ToOptional (flexibleSegment->GetControlPoints ());
        if (controlPoints.has_value ()) {
            const auto& controlPointList = detailsOs.AddList<GS::ObjectState> ("controlPoints");
            for (const auto& point : controlPoints.value ()) {
                controlPointList (Create3DCoordinateObjectState (API_Coord3D { point.x, point.y, point.z }));
            }
        }
        // A flexible segment placed as a polyline (Piping) has its line and spline parts.
        ACAPI::Result<FlexibleSegmentPolyline> polyline = flexibleSegment->GetPolyline ();
        if (polyline.IsOk ()) {
            AddFlexibleSegmentPolyline (detailsOs, "polyline", *polyline);
        }
        // The size ModifyMEPElements writes with the same keys.
        AddNumberIfAvailable (detailsOs, "width", flexibleSegment->GetWidth ());
        AddNumberIfAvailable (detailsOs, "height", flexibleSegment->GetHeight ());
    } else if (typeName == "Elbow") {
#ifdef ServerMainVers_2900
        ACAPI::Result<ACAPI::MEP::Elbow> elbow = ACAPI::MEP::Elbow::Get (elemId);
        if (elbow.IsErr ()) {
            return CreateErrorResponse (elbow.UnwrapErr ().kind, "Failed to get the elbow.");
        }
        AddNumberIfAvailable (detailsOs, "factorRadius", elbow->GetFactorRadius ());
        AddNumberIfAvailable (detailsOs, "insulationThickness", elbow->GetInsulationThickness ());
        AddGuidIfAvailable (detailsOs, "preferenceTableId", elbow->GetPreferenceTable ());
        AddElementIdIfAvailable (detailsOs, "routingNodeId", elbow->GetRoutingNodeId ());
#else
        // Archicad 28 has no Elbow class; its elbows are bends (see GetMEPElementTypeName).
        return CreateErrorResponse (APIERR_NOTSUPPORTED, "The details of elbows are available from Archicad 29.");
#endif
    } else if (typeName == "Branch") {
        ACAPI::Result<ACAPI::MEP::Branch> branch = ACAPI::MEP::Branch::Get (elemId);
        if (branch.IsErr ()) {
            return CreateErrorResponse (branch.UnwrapErr ().kind, "Failed to get the branch.");
        }
        AddNumberIfAvailable (detailsOs, "branchAngle", branch->GetBranchAngle ());
        AddNumberIfAvailable (detailsOs, "branchLength", branch->GetBranchLength ());
        AddNumberIfAvailable (detailsOs, "insulationThickness", branch->GetInsulationThickness ());
    } else if (typeName == "Transition") {
        ACAPI::Result<ACAPI::MEP::Transition> transition = ACAPI::MEP::Transition::Get (elemId);
        if (transition.IsErr ()) {
            return CreateErrorResponse (transition.UnwrapErr ().kind, "Failed to get the transition.");
        }
        AddNumberIfAvailable (detailsOs, "insulationThickness", transition->GetInsulationThickness ());
        AddNumberIfAvailable (detailsOs, "offsetY", transition->GetOffsetY ());
        AddNumberIfAvailable (detailsOs, "offsetZ", transition->GetOffsetZ ());
        AddGuidIfAvailable (detailsOs, "widerPortId", transition->GetWiderPortID ());
        AddGuidIfAvailable (detailsOs, "narrowerPortId", transition->GetNarrowerPortID ());
        AddElementIdIfAvailable (detailsOs, "routingNodeId", transition->GetRoutingNodeId ());
#ifdef ServerMainVers_2900
        AddGuidIfAvailable (detailsOs, "preferenceTableId", transition->GetPreferenceTable ());
        AddBoolIfAvailable (detailsOs, "isControlledByPreference", transition->IsControlledByPreference ());
#endif
    }

    // The placement ModifyMEPElements writes, with the same keys and read from the same
    // ModifiableElement (terminals, accessories, equipment, fittings, flexible segments and the
    // other modifiable elements), so it can be sent back.
    ACAPI::Result<ModifiableElement> modifiableElement = ModifiableElement::Get (elemId);
    if (modifiableElement.IsOk ()) {
        detailsOs.Add ("anchorPoint", Create3DCoordinateObjectState (modifiableElement->GetAnchorPoint ()));
        detailsOs.Add ("orientation", CreateMEPOrientationObjectState (modifiableElement->GetOrientation ()));
        detailsOs.Add ("libraryPartId", CreateGuidObjectState (modifiableElement->GetObjectId ()));
        // ElementBase::GetObjectXSize and GetObjectYSize exist from Archicad 30 (MEPElementBase.hpp
        // of the 29 DevKit has neither, and AddElectricalPlacement is in an Archicad 30 block too).
#ifdef ServerMainVers_3000
        detailsOs.Add ("xSize", modifiableElement->GetObjectXSize ());
        detailsOs.Add ("ySize", modifiableElement->GetObjectYSize ());
#endif
    }

    return detailsOs;
}

std::optional<GS::ObjectState> GetDetailsOfMEPElement (const API_Elem_Head& header)
{
    const API_Guid& classId = header.type.classID;
    const ACAPI::MEP::UniqueID elemId = Adapter::UniqueID (header.guid);
    if (IsRoutingElement (classId)) {
        ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (elemId);
        if (routingElement.IsErr ()) {
            return CreateErrorResponse (routingElement.UnwrapErr ().kind, "Failed to get the routing element.");
        }
        return CreateMEPRoutingElementDetails (header.guid, *routingElement);
    }
    if (classId == VentilationRoutingSegmentID || classId == PipingRoutingSegmentID || classId == CableCarrierRoutingSegmentID) {
        ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (elemId);
        if (segment.IsErr ()) {
            return CreateErrorResponse (segment.UnwrapErr ().kind, "Failed to get the routing segment.");
        }
        return CreateMEPRoutingSegmentDetails (elemId, *segment);
    }
    if (classId == VentilationRoutingNodeID || classId == PipingRoutingNodeID || classId == CableCarrierRoutingNodeID) {
        ACAPI::Result<RoutingNode> node = RoutingNode::Get (elemId);
        if (node.IsErr ()) {
            return CreateErrorResponse (node.UnwrapErr ().kind, "Failed to get the routing node.");
        }
        return CreateMEPRoutingNodeDetails (elemId, *node);
    }
    const GS::UniString typeName = GetMEPElementTypeName (classId);
    if (typeName.IsEmpty ()) {
        return std::nullopt;
    }
    return CreateMEPElementDetails (header.guid, classId, typeName);
}

#endif

GetMEPElementDetailsCommand::GetMEPElementDetailsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPElementDetailsCommand::GetName () const
{
    return "GetMEPElementDetails";
}

GS::Optional<GS::UniString> GetMEPElementDetailsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetMEPElementDetailsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementDetails": {
                "type": "array",
                "description": "The details of the given MEP elements, in the order of the input, or an error for an element that is not an MEP element, and in Archicad 28 for an elbow. A value that cannot be read is left out.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/MEPElementDetails"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementDetails"
        ]
    })";
}

GS::ObjectState GetMEPElementDetailsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elements' parameter.");
    }

    GS::ObjectState response;
    const auto& elementDetails = response.AddList<GS::ObjectState> ("elementDetails");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);

        API_Elem_Head header = {};
        header.guid = elemGuid;
        if (ACAPI_Element_GetHeader (&header) != NoError) {
            elementDetails (CreateErrorResponse (APIERR_BADID, "Failed to get the element."));
            continue;
        }
        const GS::UniString typeName = GetMEPElementTypeName (header.type.classID);
        if (typeName.IsEmpty ()) {
            elementDetails (CreateErrorResponse (APIERR_BADPARS, "The element is not an MEP element."));
            continue;
        }

        elementDetails (CreateMEPElementDetails (elemGuid, header.type.classID, typeName));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

#ifdef ServerMainVers_2800

static GS::ObjectState CreateDistributionSystemTreeNodeDetails (const DistributionSystemsGraphTreeNode& node)
{
    GS::ObjectState nodeOs;
    nodeOs.Add ("elementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (node.GetElement ())));
    nodeOs.Add ("depth", static_cast<Int32> (node.GetDepthFromRootNode ()));
    const std::optional<ACAPI::MEP::UniqueID> previousElementId = node.GetPreviousElement ();
    if (previousElementId.has_value ()) {
        nodeOs.Add ("previousElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (previousElementId.value ())));
    }
    const std::optional<ACAPI::MEP::UniqueID> portIdOfPreviousElement = node.GetConnectedPortFromPreviousElement ();
    if (portIdOfPreviousElement.has_value ()) {
        nodeOs.Add ("connectedPortIdOfPreviousElement", APIGuidToString (MEPUniqueIDToAPIGuid (portIdOfPreviousElement.value ())));
    }
    const std::optional<ACAPI::MEP::UniqueID> portIdOfThisElement = node.GetConnectedPortFromThisElement ();
    if (portIdOfThisElement.has_value ()) {
        nodeOs.Add ("connectedPortIdOfThisElement", APIGuidToString (MEPUniqueIDToAPIGuid (portIdOfThisElement.value ())));
    }
    const auto& nextElements = nodeOs.AddList<GS::ObjectState> ("nextElements");
    for (const ACAPI::MEP::UniqueID& nextElementId : node.GetNextElements ()) {
        nextElements (CreateElementIdObjectState (MEPUniqueIDToAPIGuid (nextElementId)));
    }
    return nodeOs;
}

// Adds the nodes of the system's tree in the order TraverseTree visits them, from the root element
// on. Left out when the tree cannot be read. Whether the return value of the traversal function
// continues or stops the traversal is not known here, so the tree is read with true first, and read
// again with false when that stopped at the root although the root has next elements.
static void AddDistributionSystemTree (GS::ObjectState& systemOs, const DistributionSystem& system)
{
    GS::Array<GS::ObjectState> nodes;
    bool rootHasNextElements = false;
    const auto readTree = [&] (bool returnValue) -> bool {
        nodes.Clear ();
        rootHasNextElements = false;
        ACAPI::Result<void> result = system.TraverseTree ([&] (const DistributionSystemsGraphTreeNode& node) -> bool {
            if (nodes.IsEmpty ()) {
                rootHasNextElements = !node.GetNextElements ().empty ();
            }
            nodes.Push (CreateDistributionSystemTreeNodeDetails (node));
            return returnValue;
        });
        return result.IsOk ();
    };

    bool isRead = readTree (true);
    if (isRead && nodes.GetSize () == 1 && rootHasNextElements) {
        isRead = readTree (false);
    }
    if (!isRead) {
        return;
    }
    const auto& tree = systemOs.AddList<GS::ObjectState> ("tree");
    for (const GS::ObjectState& nodeOs : nodes) {
        tree (nodeOs);
    }
}

#endif

GetMEPDistributionSystemsCommand::GetMEPDistributionSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPDistributionSystemsCommand::GetName () const
{
    return "GetMEPDistributionSystems";
}

GS::Optional<GS::UniString> GetMEPDistributionSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "includeTree": {
                "type": "boolean",
                "description": "Whether to return the tree of each system: its elements from the root element on, each with the element it is connected to on the way from the root. False when not given."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetMEPDistributionSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "distributionSystems": {
                "type": "array",
                "description": "The distribution systems of the project.",
                "items": {
                    "$ref": "#/MEPDistributionSystem"
                }
            },
            "ports": {
                "type": "array",
                "description": "The ports in the distribution systems graph (see GetMEPPorts).",
                "items": {
                    "$ref": "#/Guid"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "distributionSystems"
        ]
    })";
}

GS::ObjectState GetMEPDistributionSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    bool includeTree = false;
    parameters.Get ("includeTree", includeTree);

    ACAPI::Result<DistributionSystemsGraph> graph = CreateDistributionSystemsGraph ();
    if (graph.IsErr ()) {
        return CreateErrorResponse (graph.UnwrapErr ().kind, "Failed to create the distribution systems graph.");
    }

    GS::ObjectState response;
    const auto& distributionSystems = response.AddList<GS::ObjectState> ("distributionSystems");

#ifdef ServerMainVers_2900
    // Each physical system with a root element, as (physical system, root element).
    std::vector<std::pair<ACAPI::MEP::UniqueID, ACAPI::MEP::UniqueID>> rootsOfPhysicalSystems;
    ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> groupIds = GetSystemGroupIDs ();
    if (groupIds.IsOk ()) {
        for (const ACAPI::MEP::UniqueID& groupId : groupIds.Unwrap ()) {
            ACAPI::Result<SystemGroup> group = SystemGroup::Get (groupId);
            if (group.IsErr ()) {
                continue;
            }
            for (const ACAPI::MEP::UniqueID& physicalSystemId : group->GetSystemIDs ()) {
                ACAPI::Result<PhysicalSystem> physicalSystem = PhysicalSystem::Get (physicalSystemId);
                if (physicalSystem.IsErr ()) {
                    continue;
                }
                const std::optional<ACAPI::MEP::UniqueID> root = physicalSystem->GetRootElementId ();
                if (root.has_value ()) {
                    rootsOfPhysicalSystems.emplace_back (physicalSystemId, root.value ());
                }
            }
        }
    }
#endif

    for (const DistributionSystem& system : graph->GetSystems ()) {
        GS::ObjectState systemOs;

        ACAPI::Result<Domain> domain = system.GetMEPDomain ();
        systemOs.Add ("domain", domain.IsOk () ? DomainToString (domain.Unwrap ()) : GS::UniString ("Unknown"));

        ACAPI::Result<API_AttributeIndex> systemCategory = system.GetSystemCategory ();
        if (systemCategory.IsOk ()) {
            systemOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (systemCategory.Unwrap ()));
        }

        const auto& elements = systemOs.AddList<GS::ObjectState> ("elements");
        ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> systemElements = system.GetElements ();
        if (systemElements.IsOk ()) {
            for (const ACAPI::MEP::UniqueID& elementId : systemElements.Unwrap ()) {
                elements (CreateElementIdObjectState (MEPUniqueIDToAPIGuid (elementId)));
            }
        }

#ifdef ServerMainVers_2900
        ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> physicalSystemIds = system.GetPhysicalSystemIDs ();
        if (physicalSystemIds.IsOk ()) {
            std::vector<ACAPI::MEP::UniqueID> systemIds = physicalSystemIds.Unwrap ();
            // Archicad 29 and 30 (#3814) list no physical system for a distribution system whose element is the root of
            // one, which GetMEPPhysicalSystemsOfElements finds (mep_system_groups_and_physical_systems.json),
            // so the physical systems rooted on one of its elements are added.
            const auto contains = [] (const std::vector<ACAPI::MEP::UniqueID>& ids, const ACAPI::MEP::UniqueID& id) {
                return std::any_of (ids.begin (), ids.end (), [&] (const ACAPI::MEP::UniqueID& other) { return other.GetGuid () == id.GetGuid (); });
            };
            if (systemElements.IsOk ()) {
                for (const std::pair<ACAPI::MEP::UniqueID, ACAPI::MEP::UniqueID>& rooted : rootsOfPhysicalSystems) {
                    if (contains (systemElements.Unwrap (), rooted.second) && !contains (systemIds, rooted.first)) {
                        systemIds.push_back (rooted.first);
                    }
                }
            }
            const auto& physicalSystems = systemOs.AddList<GS::ObjectState> ("physicalSystemIds");
            for (const ACAPI::MEP::UniqueID& physicalSystemId : systemIds) {
                physicalSystems (CreateGuidObjectState (MEPUniqueIDToAPIGuid (physicalSystemId)));
            }
        }
#endif

        if (includeTree) {
            AddDistributionSystemTree (systemOs, system);
        }

        distributionSystems (systemOs);
    }

    const auto& ports = response.AddList<GS::UniString> ("ports");
    for (const ACAPI::MEP::UniqueID& portId : graph->GetPorts ()) {
        ports (APIGuidToString (MEPUniqueIDToAPIGuid (portId)));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

#ifdef ServerMainVers_2800
// Archicad sizes a circular segment by the reference id of a row of its preference table: a width set
// on it is dropped and a reference id no row has is ignored, and either way the segment keeps its size.
// So a width is turned into the reference id of the row with that diameter (the given reference id if
// that row has it), and a reference id alone must be one of a valid row. Gives the refusal, without its
// "nothing was ..." ending, when no row fits. A reference id alone is let through when the segment's
// table is not a circular one, as there is no row to check it against.
template <typename TableT>
static std::optional<GS::UniString> FindReferenceIdOfCircularSizeInTable (const ACAPI::MEP::UniqueID& tableId, const std::optional<double>& width, const std::optional<uint32_t>& givenReferenceId, uint32_t& referenceId)
{
    constexpr double DiameterTolerance = 0.0005;
    ACAPI::Result<TableT> table = TableT::Get (tableId);
    if (table.IsErr ()) {
        if (!width.has_value ()) {
            referenceId = givenReferenceId.value ();
            return std::nullopt;
        }
        return GS::UniString::Printf ("The 'crossSectionWidth' %g of a circular segment must be a diameter of its circular preference table, but the segment's preference table is not a circular one; give a circular 'preferenceTableId'", *width);
    }
    std::optional<uint32_t> referenceIdOfWidth;
    GS::UniString diameters;
    for (uint32_t i = 0; i < table->GetSize (); ++i) {
        ACAPI::Result<double> diameter = table->GetDiameter (i);
        ACAPI::Result<uint32_t> rowReferenceId = table->GetReferenceId (i);
        ACAPI::Result<bool> isRowValid = table->IsRowValid (i);
        if (diameter.IsErr () || rowReferenceId.IsErr () || (isRowValid.IsOk () && !*isRowValid)) {
            continue;
        }
        diameters += GS::UniString::Printf ("%s%g (%u)", diameters.IsEmpty () ? "" : ", ", *diameter, *rowReferenceId);
        if (width.has_value () && std::fabs (*diameter - *width) > DiameterTolerance) {
            continue;
        }
        if (!givenReferenceId.has_value () || *givenReferenceId == *rowReferenceId) {
            referenceId = *rowReferenceId;
            return std::nullopt;
        }
        if (width.has_value () && !referenceIdOfWidth.has_value ()) {
            referenceIdOfWidth = *rowReferenceId;
        }
    }
    const GS::UniString diameterList = diameters.IsEmpty () ? GS::UniString ("none") : diameters;
    if (!width.has_value ()) {
        return GS::UniString::Printf ("No valid row of the segment's circular preference table has the 'crossSectionReferenceId' %u (a circular segment takes its size from a row); its diameters (reference ids) are %T; give one of them",
            *givenReferenceId, diameterList.ToPrintf ());
    }
    if (referenceIdOfWidth.has_value ()) {
        return GS::UniString::Printf ("The 'crossSectionWidth' %g and the 'crossSectionReferenceId' %u disagree: in the segment's circular preference table the diameter %g is reference id %u; give one of them",
            *width, *givenReferenceId, *width, *referenceIdOfWidth);
    }
    return GS::UniString::Printf ("No row of the segment's circular preference table has the diameter %g given in 'crossSectionWidth' (a circular segment takes its size from a row); its diameters (reference ids) are %T; give one of them or a 'crossSectionReferenceId'",
        *width, diameterList.ToPrintf ());
}

static std::optional<GS::UniString> FindReferenceIdOfCircularSize (Domain domain, const ACAPI::MEP::UniqueID& tableId, const std::optional<double>& width, const std::optional<uint32_t>& givenReferenceId, uint32_t& referenceId)
{
    if (domain == Domain::Piping) {
        return FindReferenceIdOfCircularSizeInTable<PipeSegmentPreferenceTable> (tableId, width, givenReferenceId, referenceId);
    }
    return FindReferenceIdOfCircularSizeInTable<DuctCircularSegmentPreferenceTable> (tableId, width, givenReferenceId, referenceId);
}
#endif

CreateMEPRoutingElementsCommand::CreateMEPRoutingElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateMEPRoutingElementsCommand::GetName () const
{
    return "CreateMEPRoutingElements";
}

GS::Optional<GS::UniString> CreateMEPRoutingElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "routingElementsData": {
                "type": "array",
                "description": "Array of data to create MEP routing elements.",
                "items": {
                    "$ref": "#/MEPRoutingElementData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "routingElementsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateMEPRoutingElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateMEPRoutingElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> routingElementsData;
    if (!parameters.Get ("routingElementsData", routingElementsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'routingElementsData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");
    const Stories stories = GetStories ();

    // Created in the model whatever window is in front (ModelDatabaseScope).
    const ModelDatabaseScope modelDatabase;
    if (modelDatabase.GetError () != NoError) {
        return CreateErrorResponse (modelDatabase.GetError (), "Failed to make the floor plan the current database, which is needed to create a routing element, so nothing was created.");
    }

    ACAPI_CallUndoableCommand ("Create MEP Routing Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& routingElementData : routingElementsData) {
            GS::UniString domainStr;
            routingElementData.Get ("domain", domainStr);
            const std::optional<Domain> domain = DomainFromString (domainStr);
            if (!domain.has_value ()) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Invalid 'domain' parameter."));
                continue;
            }

            GS::Array<GS::ObjectState> nodeCoordinates;
            if (!routingElementData.Get ("nodeCoordinates", nodeCoordinates) || nodeCoordinates.GetSize () < 2) {
                elements (CreateErrorResponse (APIERR_BADPARS, "The 'nodeCoordinates' parameter must contain at least 2 coordinates."));
                continue;
            }

            // The layer is checked before anything is placed, so a missing or locked layer does not
            // leave a route on the routing tool's default layer.
            Int32 layerIndex = 0;
            const bool hasLayerIndex = routingElementData.Get ("layerIndex", layerIndex) && layerIndex > 0;
            if (hasLayerIndex) {
                const GS::Optional<GS::ObjectState> layerError = GetErrorIfLayerNotUsable (layerIndex);
                if (layerError.HasValue ()) {
                    elements (layerError.Get ());
                    continue;
                }
            }

            std::optional<short> floorIndex;
            const GS::Optional<GS::ObjectState> floorIndexError = GetFloorIndexParameter (routingElementData, stories, floorIndex);
            if (floorIndexError.HasValue ()) {
                elements (floorIndexError.Get ());
                continue;
            }

            // The MEP system is resolved before anything is placed, so an unknown one does not place a route without a system.
            const GS::ObjectState* mepSystemId = routingElementData.Get ("mepSystemId");
            const API_AttributeIndex mepSystem = mepSystemId != nullptr ? GetAttributeIndexFromGuid (API_MEPSystemID, GetGuidFromObjectState (*mepSystemId)) : ACAPI_CreateAttributeIndex (-1);
            if (mepSystemId != nullptr && mepSystem == ACAPI_CreateAttributeIndex (-1)) {
                elements (CreateErrorResponse (APIERR_BADID, "The 'mepSystemId' is not an MEP system attribute."));
                continue;
            }

            const GS::ObjectState* defaults = routingElementData.Get ("defaults");
            const GS::ObjectState* nodeDefaults = defaults != nullptr ? defaults->Get ("routingNode") : nullptr;
#ifndef ServerMainVers_2900
            // Archicad 28 calls the elbow default a bend default, and its transition default has no setters.
            if (nodeDefaults != nullptr) {
                elements (CreateErrorResponse (APIERR_NOTSUPPORTED, "The 'defaults.routingNode' parameter requires Archicad 29 or newer."));
                continue;
            }
#endif

            // The preference table ids are checked before anything is placed: a value that is not a
            // guid string (e.g. {"guid": ...}) would otherwise be ignored and the default table used.
            API_Guid preferenceTableGuid = APINULLGuid;
            const OptionalGuidField preferenceTableIdField = GetOptionalGuidField (routingElementData, "preferenceTableId", preferenceTableGuid);
            if (preferenceTableIdField == OptionalGuidField::Invalid) {
                elements (CreateErrorResponse (APIERR_BADPARS, "The 'preferenceTableId' parameter must be a guid string; nothing was placed."));
                continue;
            }
            if (nodeDefaults != nullptr) {
                const GS::ObjectState* elbowDefaults = nodeDefaults->Get ("elbow");
                const GS::ObjectState* transitionDefaults = nodeDefaults->Get ("transition");
                API_Guid unusedGuid = APINULLGuid;
                if ((elbowDefaults != nullptr && GetOptionalGuidField (*elbowDefaults, "preferenceTableId", unusedGuid) == OptionalGuidField::Invalid) ||
                    (transitionDefaults != nullptr && GetOptionalGuidField (*transitionDefaults, "preferenceTableId", unusedGuid) == OptionalGuidField::Invalid)) {
                    elements (CreateErrorResponse (APIERR_BADPARS, "A 'preferenceTableId' of 'defaults.routingNode' must be a guid string; nothing was placed."));
                    continue;
                }
            }

            ACAPI::Result<RoutingElementDefault> routingElementDefault = CreateRoutingElementDefault (domain.value ());
            if (routingElementDefault.IsErr ()) {
                elements (CreateErrorResponse (routingElementDefault.UnwrapErr ().kind, "Failed to create the routing element default." + MEPDomainUnavailableNote ()));
                continue;
            }

#ifdef ServerMainVers_2900
            RoutingNodeDefault nodeDefault = routingElementDefault->GetRoutingNodeDefault ();
            if (nodeDefaults != nullptr) {
                const std::optional<ACAPI::Error> nodeDefaultsError = ApplyRoutingNodeDefaults (nodeDefault, *nodeDefaults);
                if (nodeDefaultsError.has_value ()) {
                    elements (CreateErrorResponse (nodeDefaultsError->kind, "A value of the 'defaults.routingNode' parameter could not be set; nothing was placed."));
                    continue;
                }
            }
#endif

            RoutingSegmentDefault segmentDefault = routingElementDefault->GetRoutingSegmentDefault ();
            double width = 0.0;
            double height = 0.0;
            GS::UniString shapeStr;
            Int32 referenceId = -1;
            const bool hasWidth = routingElementData.Get ("crossSectionWidth", width);
            const bool hasHeight = routingElementData.Get ("crossSectionHeight", height);
            const bool hasShape = routingElementData.Get ("crossSectionShape", shapeStr);
            const bool hasReferenceId = routingElementData.Get ("crossSectionReferenceId", referenceId);
            const bool hasPreferenceTableId = preferenceTableIdField == OptionalGuidField::Valid;
            const std::optional<ConnectorShape> shape = hasShape ? ConnectorShapeFromString (shapeStr) : std::nullopt;
            // The preference table and the shape are set first, because the reference id and the width
            // of a circular segment are resolved against the table the segment then uses. The default
            // is not placed yet, so a refused width leaves nothing behind.
            if (hasPreferenceTableId || shape.has_value ()) {
                segmentDefault.Modify ([&](RoutingSegmentDefault::Modifier& modifier) {
                    if (hasPreferenceTableId) {
                        modifier.SetPreferenceTableId (Adapter::UniqueID (preferenceTableGuid));
                    }
                    if (shape.has_value ()) {
                        modifier.SetCrossSectionShape (shape.value ());
                    }
                });
            }
            const std::optional<uint32_t> givenReferenceId = hasReferenceId && referenceId >= 0 ? std::optional<uint32_t> (static_cast<uint32_t> (referenceId)) : std::nullopt;
            std::optional<uint32_t> tableReferenceId;
            if ((hasWidth || givenReferenceId.has_value ()) && domain.value () != Domain::CableCarrier && segmentDefault.GetCrossSectionShape () == ConnectorShape::Circular) {
                uint32_t foundReferenceId = 0;
                const std::optional<GS::UniString> sizeRefusal = FindReferenceIdOfCircularSize (domain.value (), segmentDefault.GetPreferenceTableId (), hasWidth ? std::optional<double> (width) : std::nullopt, givenReferenceId, foundReferenceId);
                if (sizeRefusal.has_value ()) {
                    elements (CreateErrorResponse (APIERR_BADPARS, sizeRefusal.value () + "; nothing was placed."));
                    continue;
                }
                tableReferenceId = foundReferenceId;
            }
            if (hasWidth || hasHeight || hasReferenceId) {
                segmentDefault.Modify ([&](RoutingSegmentDefault::Modifier& modifier) {
                    if (hasWidth && !tableReferenceId.has_value ()) {
                        modifier.SetCrossSectionWidth (width);
                    }
                    if (hasHeight) {
                        modifier.SetCrossSectionHeight (height);
                    }
                    if (tableReferenceId.has_value ()) {
                        modifier.SetCrossSectionReferenceId (tableReferenceId.value ());
                    } else if (hasReferenceId && referenceId >= 0) {
                        modifier.SetCrossSectionReferenceId (static_cast<uint32_t> (referenceId));
                    }
                });
            }

            routingElementDefault->Modify ([&](RoutingElementDefault::Modifier& modifier) {
                modifier.SetRoutingSegmentDefault (segmentDefault);
#ifdef ServerMainVers_2900
                if (nodeDefaults != nullptr) {
                    modifier.SetRoutingNodeDefault (nodeDefault);
                }
#endif
                if (mepSystemId != nullptr) {
                    modifier.SetMEPSystem (mepSystem);
                }
            });

            std::vector<API_Coord3D> coordinates;
            for (const GS::ObjectState& nodeCoordinate : nodeCoordinates) {
                coordinates.push_back (Get3DCoordinateFromObjectState (nodeCoordinate));
            }

            ACAPI::Result<ACAPI::MEP::UniqueID> newElementId = routingElementDefault->Place (
                coordinates,
                std::map<UInt32, RoutingSegmentRectangularCrossSectionData> {},
                std::map<UInt32, RoutingSegmentCircularCrossSectionData> {});
            if (newElementId.IsErr ()) {
                elements (CreateErrorResponse (newElementId.UnwrapErr ().kind, "Failed to place the routing element." + MEPDomainUnavailableNote ()));
                continue;
            }
            const ACAPI::MEP::UniqueID placedId = newElementId.Unwrap ();

            if (hasLayerIndex) {
                const GSErrCode layerErr = SetLayerOfRoutingElement (placedId, ACAPI_CreateAttributeIndex (layerIndex));
                if (layerErr != NoError) {
                    // The route stays placed, so its guid is given in the message to let the caller find it.
                    elements (CreateErrorResponse (layerErr, GS::UniString::Printf (
                        "The routing element with guid %T was placed, but the layer of it or of some of its parts could not be set.",
                        APIGuidToString (MEPUniqueIDToAPIGuid (placedId)).ToPrintf ())));
                    continue;
                }
            }

            if (floorIndex.has_value ()) {
                const std::optional<HomeStoryError> floorError = SetHomeStoryOfMEPElement (placedId, true, floorIndex.value ());
                if (floorError.has_value ()) {
                    elements (CreatePlacedButHomeStoryErrorResponse (placedId, floorError.value ()));
                    continue;
                }
            }

            elements (CreateElementIdObjectState (MEPUniqueIDToAPIGuid (placedId)));
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

CreateMEPElementsCommand::CreateMEPElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateMEPElementsCommand::GetName () const
{
    return "CreateMEPElements";
}

GS::Optional<GS::UniString> CreateMEPElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsData": {
                "type": "array",
                "description": "Array of data to create MEP elements.",
                "items": {
                    "$ref": "#/MEPElementData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateMEPElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateMEPElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> elementsData;
    if (!parameters.Get ("elementsData", elementsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elementsData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");
    const Stories stories = GetStories ();

    // Created in the model whatever window is in front (ModelDatabaseScope).
    const ModelDatabaseScope modelDatabase;
    if (modelDatabase.GetError () != NoError) {
        return CreateErrorResponse (modelDatabase.GetError (), "Failed to make the floor plan the current database, which is needed to create an MEP element, so nothing was created.");
    }

    ACAPI_CallUndoableCommand ("Create MEP Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& elementData : elementsData) {
            GS::UniString typeStr;
            elementData.Get ("type", typeStr);

            const GS::ObjectState* position = elementData.Get ("position");
            if (position == nullptr) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Missing 'position' parameter."));
                continue;
            }

            GS::UniString domainStr;
            elementData.Get ("domain", domainStr);
            const std::optional<Domain> domain = DomainFromString (domainStr);
            if (typeStr != "Equipment" && !domain.has_value ()) {
                elements (CreateErrorResponse (APIERR_BADPARS, "The 'domain' parameter is required for this element type."));
                continue;
            }

            Orientation orientation = { { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 } };
            const GS::ObjectState* orientationDirection = elementData.Get ("orientationDirection");
            if (orientationDirection != nullptr) {
                const API_Coord3D direction = Get3DCoordinateFromObjectState (*orientationDirection);
                orientation.direction = { direction.x, direction.y, direction.z };
            }
            const GS::ObjectState* orientationRotation = elementData.Get ("orientationRotation");
            if (orientationRotation != nullptr) {
                const API_Coord3D rotation = Get3DCoordinateFromObjectState (*orientationRotation);
                orientation.rotation = { rotation.x, rotation.y, rotation.z };
            }

            const GS::ObjectState* defaults = elementData.Get ("defaults");
            bool removeInsulation = false;
            if (defaults != nullptr && defaults->Get ("removeInsulation", removeInsulation) && removeInsulation && defaults->Contains ("insulationThickness")) {
                elements (CreateErrorResponse (APIERR_BADPARS, "The 'removeInsulation' and 'insulationThickness' parameters cannot be given together."));
                continue;
            }

            std::optional<short> floorIndex;
            const GS::Optional<GS::ObjectState> floorIndexError = GetFloorIndexParameter (elementData, stories, floorIndex);
            if (floorIndexError.HasValue ()) {
                elements (floorIndexError.Get ());
                continue;
            }

            const API_Coord3D coordinate = Get3DCoordinateFromObjectState (*position);

            if (typeStr == "Terminal") {
                ACAPI::Result<TerminalDefault> terminalDefault = CreateTerminalDefault (domain.value ());
                elements (PlaceMEPElementFromDefault (terminalDefault, elementData, domain, defaults, coordinate, orientation, floorIndex));
            } else if (typeStr == "Accessory") {
                ACAPI::Result<AccessoryDefault> accessoryDefault = CreateAccessoryDefault (domain.value ());
                elements (PlaceMEPElementFromDefault (accessoryDefault, elementData, domain, defaults, coordinate, orientation, floorIndex));
            } else if (typeStr == "Fitting") {
                ACAPI::Result<FittingDefault> fittingDefault = CreateFittingDefault (domain.value ());
                elements (PlaceMEPElementFromDefault (fittingDefault, elementData, domain, defaults, coordinate, orientation, floorIndex));
            } else {
                ACAPI::Result<EquipmentDefault> equipmentDefault = CreateEquipmentDefault ();
                elements (PlaceMEPElementFromDefault (equipmentDefault, elementData, domain, defaults, coordinate, orientation, floorIndex));
            }
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

ModifyMEPRoutingElementsCommand::ModifyMEPRoutingElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyMEPRoutingElementsCommand::GetName () const
{
    return "ModifyMEPRoutingElements";
}

GS::Optional<GS::UniString> ModifyMEPRoutingElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "routingElementsData": {
                "type": "array",
                "description": "Array of data to modify MEP routing elements. Only provided fields are changed.",
                "items": {
                    "$ref": "#/MEPRoutingElementModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "routingElementsData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyMEPRoutingElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

#ifdef ServerMainVers_2800

// The refusal of a nodePositions change that moves an end node of the route away from the tee
// (Branch) the route is connected to at that end, or nothing. Each node move is its own undoable
// modification, after which Archicad reconnects the routes at the node; with the tee left at the
// old point, Archicad 30 crashed there (TryMergeRoutingElementsAtNodes, #2929), and Tapir has no
// command that moves a tee. Checked before anything of the item is changed. An end node that keeps
// its position (within a millimeter) is not refused, so the other nodes of such a route still move.
static std::optional<GS::UniString> FindEndNodeMovedAwayFromTee (RoutingElement& routingElement, const std::vector<ACAPI::MEP::UniqueID>& nodeIds, const GS::Array<GS::ObjectState>& nodePositions)
{
    if (nodeIds.empty () || nodePositions.GetSize () != nodeIds.size ()) {
        return std::nullopt;
    }
    const struct {
        USize                                   nodeIndex;
        std::optional<ACAPI::MEP::UniqueID>     portId;
        const char*                             end;
    } routeEnds[] = {
        { 0, routingElement.GetLogicallyConnectedPortIdAtRouteBegin (), "first" },
        { nodePositions.GetSize () - 1, routingElement.GetLogicallyConnectedPortIdAtRouteEnd (), "last" }
    };
    for (const auto& routeEnd : routeEnds) {
        if (!routeEnd.portId.has_value ()) {
            continue;
        }
        ACAPI::Result<Port> port = Port::Get (routeEnd.portId.value ());
        if (port.IsErr ()) {
            continue;
        }
        const ACAPI::MEP::UniqueID connectedElementId = port->GetMEPElementId ();
        if (ACAPI::MEP::Branch::Get (connectedElementId).IsErr ()) {
            continue;
        }
        ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeIds[routeEnd.nodeIndex]);
        if (node.IsErr ()) {
            continue;
        }
        const API_Coord3D oldPosition = node->GetPosition ();
        const API_Coord3D newPosition = Get3DCoordinateFromObjectState (nodePositions[routeEnd.nodeIndex]);
        const double dx = newPosition.x - oldPosition.x;
        const double dy = newPosition.y - oldPosition.y;
        const double dz = newPosition.z - oldPosition.z;
        if (std::sqrt (dx * dx + dy * dy + dz * dz) <= 0.001) {
            continue;
        }
        return GS::UniString::Printf ("Node %u, the %s node of the route, is connected to the tee (Branch) %T and would move away from it. "
            "Moving a route end away from its tee can crash Archicad, and Tapir cannot move a tee, so nothing was changed. "
            "Keep that node at its current position; the route's other nodes can still be moved.",
            static_cast<UInt32> (routeEnd.nodeIndex), routeEnd.end,
            APIGuidToString (MEPUniqueIDToAPIGuid (connectedElementId)).ToPrintf ());
    }
    return std::nullopt;
}

#endif

GS::ObjectState ModifyMEPRoutingElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> routingElementsData;
    if (!parameters.Get ("routingElementsData", routingElementsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'routingElementsData' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // The modified routes are reported to the notification clients as changed (#1825).
    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (routingElementsData);
    const Stories stories = GetStories ();

    for (const GS::ObjectState& routingElementData : routingElementsData) {
        const GS::ObjectState* elementId = routingElementData.Get ("elementId");
        if (elementId == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'elementId' parameter."));
            continue;
        }

        ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (Adapter::UniqueID (GetGuidFromObjectState (*elementId)));
        if (routingElement.IsErr ()) {
            executionResults (CreateFailedExecutionResult (routingElement.UnwrapErr ().kind, "Failed to get the routing element."));
            continue;
        }

        double insulationThickness = 0.0;
        const bool hasInsulationThickness = routingElementData.Get ("insulationThickness", insulationThickness);
        if (hasInsulationThickness && routingElement->GetDomain () == Domain::CableCarrier) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Cable carriers have no insulation, nothing was changed."));
            continue;
        }

        // The enum values are checked before anything is changed.
        GS::UniString connectionStyleStr;
        GS::UniString preferredTransitionPlacementStr;
        const bool hasConnectionStyle = routingElementData.Get ("connectionStyle", connectionStyleStr);
        const bool hasPreferredTransitionPlacement = routingElementData.Get ("preferredTransitionPlacement", preferredTransitionPlacementStr);
        const std::optional<ConnectionStyle> connectionStyle = MEPEnumFromString (ConnectionStyleNames, connectionStyleStr);
        const std::optional<PreferredTransitionPlacement> preferredTransitionPlacement = MEPEnumFromString (PreferredTransitionPlacementNames, preferredTransitionPlacementStr);
        if ((hasConnectionStyle && !connectionStyle.has_value ()) || (hasPreferredTransitionPlacement && !preferredTransitionPlacement.has_value ())) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid 'connectionStyle' or 'preferredTransitionPlacement' value."));
            continue;
        }

        // A preference table id that is not a guid string (e.g. {"guid": ...}) would otherwise be
        // ignored with success, so it fails the item before anything is changed.
        API_Guid branchPreferenceTableGuid = APINULLGuid;
        API_Guid preferenceTableGuid = APINULLGuid;
        const OptionalGuidField branchPreferenceTableIdField = GetOptionalGuidField (routingElementData, "branchPreferenceTableId", branchPreferenceTableGuid);
        const OptionalGuidField preferenceTableIdField = GetOptionalGuidField (routingElementData, "preferenceTableId", preferenceTableGuid);
        if (branchPreferenceTableIdField == OptionalGuidField::Invalid || preferenceTableIdField == OptionalGuidField::Invalid) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The 'preferenceTableId' and 'branchPreferenceTableId' parameters must be guid strings."));
            continue;
        }

        GS::UniString cutPlanePositionStr;
        GS::UniString floorPlanDisplayOptionStr;
        GS::UniString showProjectionStr;
        GS::UniString onStoryVisibilityStr;
        const bool hasCutPlanePosition = routingElementData.Get ("cutPlanePosition", cutPlanePositionStr);
        const bool hasFloorPlanDisplayOption = routingElementData.Get ("floorPlanDisplayOption", floorPlanDisplayOptionStr);
        const bool hasShowProjection = routingElementData.Get ("showProjection", showProjectionStr);
        const bool hasOnStoryVisibility = routingElementData.Get ("onStoryVisibility", onStoryVisibilityStr);
        const bool hasFloorPlanDisplay = hasCutPlanePosition || hasFloorPlanDisplayOption || hasShowProjection || hasOnStoryVisibility;
#ifdef ServerMainVers_2900
        const std::optional<CutPlanePosition> cutPlanePosition = MEPEnumFromString (CutPlanePositionNames, cutPlanePositionStr);
        const std::optional<FloorPlanDisplayOption> floorPlanDisplayOption = MEPEnumFromString (FloorPlanDisplayOptionNames, floorPlanDisplayOptionStr);
        const std::optional<ShowProjection> showProjection = MEPEnumFromString (ShowProjectionNames, showProjectionStr);
        const std::optional<OnStoryVisibility> onStoryVisibility = MEPEnumFromString (OnStoryVisibilityNames, onStoryVisibilityStr);
        if ((hasCutPlanePosition && !cutPlanePosition.has_value ()) ||
            (hasFloorPlanDisplayOption && !floorPlanDisplayOption.has_value ()) ||
            (hasShowProjection && !showProjection.has_value ()) ||
            (hasOnStoryVisibility && !onStoryVisibility.has_value ())) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid 'cutPlanePosition', 'floorPlanDisplayOption', 'showProjection' or 'onStoryVisibility' value."));
            continue;
        }
#else
        if (hasFloorPlanDisplay) {
            executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "'cutPlanePosition', 'floorPlanDisplayOption', 'showProjection' and 'onStoryVisibility' require Archicad 29 or newer."));
            continue;
        }
#endif

        // The MEP system is resolved before anything is changed, so an unknown one does not clear the route's system.
        const GS::ObjectState* mepSystemId = routingElementData.Get ("mepSystemId");
        const API_AttributeIndex mepSystem = mepSystemId != nullptr ? GetAttributeIndexFromGuid (API_MEPSystemID, GetGuidFromObjectState (*mepSystemId)) : ACAPI_CreateAttributeIndex (-1);
        if (mepSystemId != nullptr && mepSystem == ACAPI_CreateAttributeIndex (-1)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The 'mepSystemId' is not an MEP system attribute."));
            continue;
        }

        // The home story is checked before anything is changed. It is set after the other changes, so
        // the node positions given in the same item are the ones it keeps.
        Int32 floorIndex = 0;
        const bool hasFloorIndex = GetIndexValue (routingElementData, "floorIndex", floorIndex);
        if (hasFloorIndex && (floorIndex < std::numeric_limits<short>::min () || floorIndex > std::numeric_limits<short>::max () ||
                              stories.find (static_cast<short> (floorIndex)) == stories.end ())) {
            executionResults (CreateFailedExecutionResult (APIERR_BADINDEX, "The 'floorIndex' parameter does not refer to an existing story; nothing was changed."));
            continue;
        }

        // The node positions are checked before anything is changed: a count that does not match
        // the route, and an end node moved away from its tee (#2929).
        GS::Array<GS::ObjectState> nodePositions;
        const bool hasNodePositions = routingElementData.Get ("nodePositions", nodePositions);
        std::vector<ACAPI::MEP::UniqueID> nodeIds;
        if (hasNodePositions) {
            nodeIds = routingElement->GetRoutingNodeIds ();
            if (nodePositions.GetSize () != nodeIds.size ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The size of 'nodePositions' must match the number of nodes of the route."));
                continue;
            }
            const std::optional<GS::UniString> teeRefusal = FindEndNodeMovedAwayFromTee (*routingElement, nodeIds, nodePositions);
            if (teeRefusal.has_value ()) {
                executionResults (CreateFailedExecutionResult (APIERR_REFUSEDPAR, teeRefusal.value ()));
                continue;
            }
        }

        // The width or reference id of each circular segment is checked against its table's rows
        // before anything is changed, as Archicad drops a size no row has (see FindReferenceIdOfCircularSize).
        double width = 0.0;
        double height = 0.0;
        GS::UniString shapeStr;
        Int32 referenceId = -1;
        const bool hasWidth = routingElementData.Get ("crossSectionWidth", width);
        const bool hasHeight = routingElementData.Get ("crossSectionHeight", height);
        const bool hasShape = routingElementData.Get ("crossSectionShape", shapeStr);
        const bool hasReferenceId = routingElementData.Get ("crossSectionReferenceId", referenceId);
        const bool hasPreferenceTableId = preferenceTableIdField == OptionalGuidField::Valid;
        const std::optional<ConnectorShape> shape = hasShape ? ConnectorShapeFromString (shapeStr) : std::nullopt;
        const std::optional<uint32_t> givenReferenceId = hasReferenceId && referenceId >= 0 ? std::optional<uint32_t> (static_cast<uint32_t> (referenceId)) : std::nullopt;
        GS::HashTable<API_Guid, uint32_t> tableReferenceIds;
        std::optional<GS::UniString> sizeRefusal;
        if ((hasWidth || givenReferenceId.has_value ()) && routingElement->GetDomain () != Domain::CableCarrier) {
            for (const ACAPI::MEP::UniqueID& segmentId : routingElement->GetRoutingSegmentIds ()) {
                ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
                if (segment.IsErr () || shape.value_or (segment->GetCrossSectionShape ()) != ConnectorShape::Circular) {
                    continue;
                }
                uint32_t foundReferenceId = 0;
                const ACAPI::MEP::UniqueID tableId = hasPreferenceTableId ? Adapter::UniqueID (preferenceTableGuid) : segment->GetPreferenceTableId ();
                sizeRefusal = FindReferenceIdOfCircularSize (routingElement->GetDomain (), tableId, hasWidth ? std::optional<double> (width) : std::nullopt, givenReferenceId, foundReferenceId);
                if (sizeRefusal.has_value ()) {
                    break;
                }
                tableReferenceIds.Add (MEPUniqueIDToAPIGuid (segmentId), foundReferenceId);
            }
        }
        if (sizeRefusal.has_value ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, sizeRefusal.value () + "; nothing was changed."));
            continue;
        }

        bool success = true;

        if (mepSystemId != nullptr) {
            ACAPI::Result<void> result = routingElement->Modify ([&](RoutingElement::Modifier& modifier) {
                modifier.SetMEPSystem (mepSystem);
            }, "Modify MEP System of Routing Element");
            success &= result.IsOk ();
        }

#ifdef ServerMainVers_2900
        if (hasFloorPlanDisplay) {
            bool settersSucceeded = true;
            ACAPI::Result<void> result = routingElement->Modify ([&](RoutingElement::Modifier& modifier) {
                // The floor plan display option first, the projection setting may depend on it.
                if (floorPlanDisplayOption.has_value ()) {
                    settersSucceeded &= modifier.SetFloorPlanDisplayOption (floorPlanDisplayOption.value ()).IsOk ();
                }
                if (cutPlanePosition.has_value ()) {
                    modifier.SetCutPlanePosition (cutPlanePosition.value ());
                }
                if (showProjection.has_value ()) {
                    settersSucceeded &= modifier.SetShowProjection (showProjection.value ()).IsOk ();
                }
                if (onStoryVisibility.has_value ()) {
                    modifier.SetOnStoryVisibility (onStoryVisibility.value ());
                }
            }, "Modify Floor Plan Display of Routing Element");
            success &= result.IsOk () && settersSucceeded;
        }
#endif

        if (branchPreferenceTableIdField == OptionalGuidField::Valid) {
            bool setterSucceeded = true;
            ACAPI::Result<void> result = routingElement->Modify ([&](RoutingElement::Modifier& modifier) {
                setterSucceeded = modifier.SetBranchPreferenceTableId (Adapter::UniqueID (branchPreferenceTableGuid)).IsOk ();
            }, "Modify Branch Preference Table of Routing Element");
            success &= result.IsOk () && setterSucceeded;
        }

        // The insulation first: it writes back the route's segment defaults as they were read, so it
        // must not run after the cross section and the other segment settings below are changed.
        if (hasInsulationThickness) {
            success &= SetInsulationOfRoutingElement (*routingElement, insulationThickness);
        }

        GS::UniString anchorStr;
        double referenceLineOffsetX = 0.0;
        double referenceLineOffsetY = 0.0;
        double wallThickness = 0.0;
        double flangeSize = 0.0;
        const bool hasAnchor = routingElementData.Get ("anchor", anchorStr);
        const bool hasReferenceLineOffsetX = routingElementData.Get ("referenceLineOffsetX", referenceLineOffsetX);
        const bool hasReferenceLineOffsetY = routingElementData.Get ("referenceLineOffsetY", referenceLineOffsetY);
        const bool hasWallThickness = routingElementData.Get ("wallThickness", wallThickness);
        const bool hasFlangeSize = routingElementData.Get ("flangeSize", flangeSize);
        if (hasWidth || hasHeight || hasShape || hasReferenceId || hasPreferenceTableId ||
            hasAnchor || hasReferenceLineOffsetX || hasReferenceLineOffsetY || hasWallThickness || hasFlangeSize || hasConnectionStyle) {
            for (const ACAPI::MEP::UniqueID& segmentId : routingElement->GetRoutingSegmentIds ()) {
                ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
                if (segment.IsErr ()) {
                    success = false;
                    continue;
                }
                const API_Guid segmentGuid = MEPUniqueIDToAPIGuid (segmentId);
                const std::optional<uint32_t> tableReferenceId = tableReferenceIds.ContainsKey (segmentGuid) ? std::optional<uint32_t> (tableReferenceIds[segmentGuid]) : std::nullopt;
                bool settersSucceeded = true;
                ACAPI::Result<void> result = segment->Modify ([&](RoutingSegment::Modifier& modifier) {
                    // Same order as in CreateMEPRoutingElements: table first, then the reference id
                    // that is resolved against it.
                    if (hasPreferenceTableId) {
                        modifier.SetPreferenceTableId (Adapter::UniqueID (preferenceTableGuid));
                    }
                    if (shape.has_value ()) {
                        modifier.SetCrossSectionShape (shape.value ());
                    }
                    if (hasWidth && !tableReferenceId.has_value ()) {
                        modifier.SetCrossSectionWidth (width);
                    }
                    if (hasHeight) {
                        modifier.SetCrossSectionHeight (height);
                    }
                    if (tableReferenceId.has_value ()) {
                        modifier.SetCrossSectionReferenceId (tableReferenceId.value ());
                    } else if (hasReferenceId && referenceId >= 0) {
                        modifier.SetCrossSectionReferenceId (static_cast<uint32_t> (referenceId));
                    }
                    if (hasAnchor) {
                        modifier.SetAnchor (AnchorIdFromString (anchorStr));
                    }
                    if (hasReferenceLineOffsetX) {
                        modifier.SetReferenceLineOffsetX (referenceLineOffsetX);
                    }
                    if (hasReferenceLineOffsetY) {
                        modifier.SetReferenceLineOffsetY (referenceLineOffsetY);
                    }
                    if (hasWallThickness) {
                        settersSucceeded &= modifier.SetWallThickness (wallThickness).IsOk ();
                    }
                    // The style first: a flange size is refused unless the style is already Flanged.
                    if (connectionStyle.has_value ()) {
                        settersSucceeded &= modifier.SetConnectionStyle (connectionStyle.value ()).IsOk ();
                    }
                    if (hasFlangeSize) {
                        settersSucceeded &= modifier.SetFlangeSize (flangeSize).IsOk ();
                    }
                }, "Modify Routing Segment");
                success &= result.IsOk () && settersSucceeded;
            }
        }

        if (preferredTransitionPlacement.has_value ()) {
            for (const ACAPI::MEP::UniqueID& nodeId : routingElement->GetRoutingNodeIds ()) {
                ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
                if (node.IsErr ()) {
                    success = false;
                    continue;
                }
                ACAPI::Result<void> result = node->Modify ([&](RoutingNode::Modifier& modifier) {
                    modifier.SetPreferredTransitionPlacement (preferredTransitionPlacement.value ());
                }, "Modify Preferred Transition Placement of Routing Node");
                success &= result.IsOk ();
            }
        }

        if (hasNodePositions) {
            for (USize i = 0; i < nodePositions.GetSize (); ++i) {
                ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeIds[i]);
                if (node.IsErr ()) {
                    success = false;
                    continue;
                }
                const API_Coord3D newPosition = Get3DCoordinateFromObjectState (nodePositions[i]);
                ACAPI::Result<void> result = node->Modify ([&](RoutingNode::Modifier& modifier) {
                    modifier.SetPosition (newPosition);
                }, "Modify Position of Routing Node");
                success &= result.IsOk ();
            }
        }

        std::optional<HomeStoryError> floorError;
        if (hasFloorIndex) {
            ACAPI_CallUndoableCommand ("Modify Home Story of Routing Element", [&] () -> GSErrCode {
                floorError = SetHomeStoryOfMEPElement (Adapter::UniqueID (GetGuidFromObjectState (*elementId)), true, static_cast<short> (floorIndex));
                return NoError;
            });
        }

        if (success) {
            changeReporter.MarkChanged (GetGuidFromObjectState (*elementId));
        }
        if (floorError.has_value ()) {
            executionResults (CreateFailedExecutionResult (floorError->code, GS::UniString ("The home story was not changed: ") + floorError->reason +
                (success ? ". The other changes were made." : ". Some other changes failed as well.")));
            continue;
        }
        executionResults (success
            ? CreateSuccessfulExecutionResult ()
            : CreateFailedExecutionResult (APIERR_GENERAL, "Failed to modify the routing element."));
    }

    changeReporter.Report ();

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

ModifyMEPPortsCommand::ModifyMEPPortsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyMEPPortsCommand::GetName () const
{
    return "ModifyMEPPorts";
}

GS::Optional<GS::UniString> ModifyMEPPortsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "portsData": {
                "type": "array",
                "description": "Array of data to modify MEP ports. Only provided fields are changed.",
                "items": {
                    "$ref": "#/MEPPortModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "portsData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyMEPPortsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyMEPPortsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> portsData;
    if (!parameters.Get ("portsData", portsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'portsData' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // A port is not an element, so the element owning a modified port is reported to the
    // notification clients as changed (#1825).
    ElementChangeReporter changeReporter;

    for (const GS::ObjectState& portData : portsData) {
        GS::UniString portIdStr;
        if (!portData.Get ("portId", portIdStr)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'portId' parameter."));
            continue;
        }

        const ACAPI::MEP::UniqueID portId = Adapter::UniqueID (APIGuidFromString (portIdStr.ToCStr ()));
        ACAPI::Result<Port> port = Port::Get (portId);
        if (port.IsErr ()) {
            executionResults (CreateFailedExecutionResult (port.UnwrapErr ().kind, "Failed to get the MEP port."));
            continue;
        }

        // The values are checked before anything is changed.
        GS::UniString shapeStr;
        GS::UniString connectionStyleStr;
        GS::UniString flowDirectionStr;
        GS::UniString nominalSize;
        double outerDiameter = 0.0;
        double width = 0.0;
        double height = 0.0;
        const bool hasShape = portData.Get ("shape", shapeStr);
        const bool hasConnectionStyle = portData.Get ("connectionStyle", connectionStyleStr);
        const bool hasFlowDirection = portData.Get ("flowDirection", flowDirectionStr);
        const bool hasNominalSize = portData.Get ("nominalSize", nominalSize);
        const bool hasOuterDiameter = portData.Get ("outerDiameter", outerDiameter);
        const bool hasWidth = portData.Get ("width", width);
        const bool hasHeight = portData.Get ("height", height);
        const std::optional<ConnectorShape> shape = ConnectorShapeFromString (shapeStr);
        const std::optional<ConnectionStyle> connectionStyle = MEPEnumFromString (ConnectionStyleNames, connectionStyleStr);
        const std::optional<FlowDirection> flowDirection = MEPEnumFromString (FlowDirectionNames, flowDirectionStr);
        if ((hasShape && !shape.has_value ()) ||
            (hasConnectionStyle && !connectionStyle.has_value ()) ||
            (hasFlowDirection && !flowDirection.has_value ())) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid 'shape', 'connectionStyle' or 'flowDirection' value."));
            continue;
        }
#ifndef ServerMainVers_3000
        if (hasConnectionStyle || hasNominalSize) {
            executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "'connectionStyle' and 'nominalSize' require Archicad 30 or newer."));
            continue;
        }
#endif

        // Flow direction, outer diameter and nominal size live on the domain specific port classes.
        const Domain domain = port->GetDomain ();
        if ((hasFlowDirection && domain == Domain::CableCarrier) ||
            ((hasOuterDiameter || hasNominalSize) && domain != Domain::Piping)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'flowDirection' needs a piping or ventilation port, 'outerDiameter' and 'nominalSize' need a piping port."));
            continue;
        }
        // A piping port is round: its size is its outer diameter, as in CreateMEPElements' port settings.
        if (hasHeight && domain == Domain::Piping) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'height' needs a ventilation or cable carrier port; give the size of a piping port as 'outerDiameter'."));
            continue;
        }

        const API_Guid ownerElementGuid = MEPUniqueIDToAPIGuid (port->GetMEPElementId ());
        changeReporter.Add (ownerElementGuid);

        bool success = true;

        if (hasShape || hasConnectionStyle || hasWidth || hasHeight) {
            bool settersSucceeded = true;
            ACAPI::Result<void> result = port->Modify ([&](PortBase::Modifier& modifier) {
                if (shape.has_value ()) {
                    settersSucceeded &= modifier.SetShape (shape.value ()).IsOk ();
                }
                if (hasWidth) {
                    settersSucceeded &= modifier.SetWidth (width).IsOk ();
                }
                if (hasHeight) {
                    settersSucceeded &= modifier.SetHeight (height).IsOk ();
                }
#ifdef ServerMainVers_3000
                if (connectionStyle.has_value ()) {
                    settersSucceeded &= modifier.SetConnectionStyle (connectionStyle.value ()).IsOk ();
                }
#endif
            }, "Modify MEP Port");
            success &= result.IsOk () && settersSucceeded;
        }

        if (hasFlowDirection || hasOuterDiameter || hasNominalSize) {
            bool settersSucceeded = true;
            if (domain == Domain::Piping) {
                ACAPI::Result<PipingPort> pipingPort = PipingPort::Get (portId);
                if (pipingPort.IsErr ()) {
                    success = false;
                } else {
                    ACAPI::Result<void> result = pipingPort->Modify ([&](PipingPort::Modifier& modifier) {
                        if (flowDirection.has_value ()) {
#ifdef ServerMainVers_2900
                            settersSucceeded &= modifier.SetFlowDirection (flowDirection.value ()).IsOk ();
#else
                            // Returns void in Archicad 28.
                            modifier.SetFlowDirection (flowDirection.value ());
#endif
                        }
                        if (hasOuterDiameter) {
                            settersSucceeded &= modifier.SetOuterDiameter (outerDiameter).IsOk ();
                        }
#ifdef ServerMainVers_3000
                        if (hasNominalSize) {
                            settersSucceeded &= modifier.SetNominalSize (nominalSize).IsOk ();
                        }
#endif
                    }, "Modify MEP Piping Port");
                    success &= result.IsOk () && settersSucceeded;
                }
            } else {
                ACAPI::Result<VentilationPort> ventilationPort = VentilationPort::Get (portId);
                if (ventilationPort.IsErr ()) {
                    success = false;
                } else {
                    ACAPI::Result<void> result = ventilationPort->Modify ([&](VentilationPort::Modifier& modifier) {
                        if (flowDirection.has_value ()) {
#ifdef ServerMainVers_2900
                            settersSucceeded &= modifier.SetFlowDirection (flowDirection.value ()).IsOk ();
#else
                            // Returns void in Archicad 28.
                            modifier.SetFlowDirection (flowDirection.value ());
#endif
                        }
                    }, "Modify MEP Ventilation Port");
                    success &= result.IsOk () && settersSucceeded;
                }
            }
        }

        if (success) {
            changeReporter.MarkChanged (ownerElementGuid);
        }
        executionResults (success
            ? CreateSuccessfulExecutionResult ()
            : CreateFailedExecutionResult (APIERR_GENERAL, "Failed to modify the MEP port."));
    }

    changeReporter.Report ();

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

#ifdef ServerMainVers_2800

// The largest distance between the end nodes of two routes that ConnectMEPElements closes before
// connecting them. Coordinates are read back rounded (Archicad's JSON output keeps 9 decimals), so a
// route started at an end node copied from GetMEPRoutingElements misses that end by up to about 1e-9 m.
static constexpr double RouteEndSnapTolerance = 1e-6;

// Moves an end node of the 'connectToId' route exactly onto an end node of the routing element when
// the two are closer than RouteEndSnapTolerance but not equal. ConnectLogically needs them equal:
// with the ends a rounding error apart it split the routing element at its end into a route of zero
// length and added a tee whose ports were off both routes, instead of merging the two routes, and
// the rigid segments of both were then drawn away from their nodes (Archicad 29). Returns whether a
// node was moved.
static bool SnapRouteEndOntoRouteEnd (RoutingElement& routingElement, const API_Guid& connectToGuid)
{
    ACAPI::Result<RoutingElement> connectTo = RoutingElement::Get (Adapter::UniqueID (connectToGuid));
    if (connectTo.IsErr ()) {
        return false;
    }
    const auto endNodeIds = [] (RoutingElement& route) {
        const std::vector<ACAPI::MEP::UniqueID> nodeIds = route.GetRoutingNodeIds ();
        return nodeIds.empty () ? std::vector<ACAPI::MEP::UniqueID> {} : std::vector<ACAPI::MEP::UniqueID> { nodeIds.front (), nodeIds.back () };
    };

    std::vector<API_Coord3D> routeEnds;
    for (const ACAPI::MEP::UniqueID& nodeId : endNodeIds (routingElement)) {
        ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
        if (node.IsOk ()) {
            routeEnds.push_back (node->GetPosition ());
        }
    }
    for (const ACAPI::MEP::UniqueID& nodeId : endNodeIds (*connectTo)) {
        ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
        if (node.IsErr ()) {
            continue;
        }
        const API_Coord3D position = node->GetPosition ();
        for (const API_Coord3D& routeEnd : routeEnds) {
            const double dx = routeEnd.x - position.x;
            const double dy = routeEnd.y - position.y;
            const double dz = routeEnd.z - position.z;
            const double distance = std::sqrt (dx * dx + dy * dy + dz * dz);
            if (distance > 0.0 && distance <= RouteEndSnapTolerance) {
                return node->Modify ([&] (RoutingNode::Modifier& modifier) {
                    modifier.SetPosition (routeEnd);
                }, "Connect MEP Elements").IsOk ();
            }
        }
    }
    return false;
}

#endif

#ifdef ServerMainVers_2700

// Says which condition of ConnectLogically/Connect the two elements break, as far as it can be told without modifying them.
static GS::UniString GetMEPConnectionFailureMessage (const ACAPI::Result<RoutingElement>& routingElement, const API_Guid& connectToGuid, const ACAPI::Error& error)
{
    GS::UniString message ("Failed to connect the elements. ");

    ACAPI::Result<RoutingElement> connectToRoute = RoutingElement::Get (Adapter::UniqueID (connectToGuid));
    if (connectToRoute.IsOk ()) {
        if (routingElement->GetDomain () != connectToRoute->GetDomain ()) {
            message += "The two routing elements belong to different domains.";
        } else if (!(routingElement->GetMEPSystem () == connectToRoute->GetMEPSystem ())) {
            message += "The two routing elements belong to different MEP systems.";
        } else {
            message += "The routing elements have no common point: the first or last node of 'connectToId' must lie exactly on 'routingElementId' (on its centerline). "
                       "For a tee, pass the main route as 'routingElementId' and the branch route as 'connectToId'.";
        }
    } else {
        message += "The connected port of the MEP element must match the routing element in domain and MEP system, lie on the routing element's first or last node and point in the opposite direction.";
    }

    if (!error.text.empty ()) {
        message += GS::UniString (" Archicad: ") + error.text.c_str ();
    }
    return message;
}

#endif

ConnectMEPElementsCommand::ConnectMEPElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ConnectMEPElementsCommand::GetName () const
{
    return "ConnectMEPElements";
}

GS::Optional<GS::UniString> ConnectMEPElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "connectionsData": {
                "type": "array",
                "description": "Array of connections to create.",
                "items": {
                    "$ref": "#/MEPConnectionData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "connectionsData"
        ]
    })";
}

GS::Optional<GS::UniString> ConnectMEPElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "connectionResults": {
                "$ref": "#/MEPConnectionResultsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "connectionResults"
        ]
    })";
}

GS::ObjectState ConnectMEPElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> connectionsData;
    if (!parameters.Get ("connectionsData", connectionsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'connectionsData' parameter.");
    }

    GS::ObjectState response;
    const auto& connectionResults = response.AddList<GS::ObjectState> ("connectionResults");

    // The connected routes are reported to the notification clients as changed (#1825), the
    // elements they connect to when their modification stamp changed or they were deleted.
    ElementChangeReporter changeReporter;

    for (const GS::ObjectState& connectionData : connectionsData) {
        const GS::ObjectState* routingElementId = connectionData.Get ("routingElementId");
        const GS::ObjectState* connectToId = connectionData.Get ("connectToId");
        if (routingElementId == nullptr || connectToId == nullptr) {
            connectionResults (CreateErrorResponse (APIERR_BADPARS, "Missing 'routingElementId' or 'connectToId' parameter."));
            continue;
        }

        ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (Adapter::UniqueID (GetGuidFromObjectState (*routingElementId)));
        if (routingElement.IsErr ()) {
            connectionResults (CreateErrorResponse (routingElement.UnwrapErr ().kind, "Failed to get the routing element."));
            continue;
        }

        changeReporter.Add (GetGuidFromObjectState (*routingElementId));
        changeReporter.Add (GetGuidFromObjectState (*connectToId));

        // The snap and the connection are one undo step; a failed connection returns an error from
        // it, so Archicad reverts the snap too and the model is left as it was.
        std::optional<RouteConnectionResult> connectionResult;
        std::optional<ACAPI::Error> connectionError;
        GSErrCode modifyError = NoError;
        ACAPI_CallUndoableCommand ("Connect MEP Elements", [&] () -> GSErrCode {
            SnapRouteEndOntoRouteEnd (*routingElement, GetGuidFromObjectState (*connectToId));
            // Read again: a snapped node changed the routes.
            ACAPI::Result<RoutingElement> route = RoutingElement::Get (Adapter::UniqueID (GetGuidFromObjectState (*routingElementId)));
            if (route.IsErr ()) {
                modifyError = route.UnwrapErr ().kind;
                return APIERR_CANCEL;
            }
            ACAPI::Result<void> modifyResult = route->Modify ([&](RoutingElement::Modifier& modifier) {
                ACAPI::Result<RouteConnectionResult> result = modifier.ConnectLogically (Adapter::UniqueID (GetGuidFromObjectState (*connectToId)));
                if (result.IsOk ()) {
                    connectionResult = result.Unwrap ();
                } else {
                    connectionError = result.UnwrapErr ();
                }
            }, "Connect MEP Elements");
            if (modifyResult.IsErr ()) {
                modifyError = modifyResult.UnwrapErr ().kind;
            }
            return connectionResult.has_value () ? NoError : APIERR_CANCEL;
        });

        if (connectionError.has_value ()) {
            connectionResults (CreateErrorResponse (connectionError->kind, GetMEPConnectionFailureMessage (routingElement, GetGuidFromObjectState (*connectToId), *connectionError)));
            continue;
        }
        if (modifyError != NoError || !connectionResult.has_value ()) {
            connectionResults (CreateErrorResponse (modifyError != NoError ? modifyError : APIERR_GENERAL, "Failed to connect the elements."));
            continue;
        }

        GS::ObjectState connectionResultOs;
        if (connectionResult->deletedRoutingElementId.has_value ()) {
            connectionResultOs.Add ("deletedRoutingElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (connectionResult->deletedRoutingElementId.value ())));
        }
        if (connectionResult->splittedRoutingElementId.has_value ()) {
            connectionResultOs.Add ("splitRoutingElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (connectionResult->splittedRoutingElementId.value ())));
        }
        if (connectionResult->createdBranchId.has_value ()) {
            connectionResultOs.Add ("createdBranchId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (connectionResult->createdBranchId.value ())));
        }
        changeReporter.MarkChanged (GetGuidFromObjectState (*routingElementId));
        connectionResults (connectionResultOs);
    }

    changeReporter.Report ();

    return response;
#elif defined (ServerMainVers_2700)
    GS::Array<GS::ObjectState> connectionsData;
    if (!parameters.Get ("connectionsData", connectionsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'connectionsData' parameter.");
    }

    GS::ObjectState response;
    const auto& connectionResults = response.AddList<GS::ObjectState> ("connectionResults");

    // The connected routes are reported to the notification clients as changed (#1825), the
    // elements they connect to when their modification stamp changed or they were deleted.
    ElementChangeReporter changeReporter;

    for (const GS::ObjectState& connectionData : connectionsData) {
        const GS::ObjectState* routingElementId = connectionData.Get ("routingElementId");
        const GS::ObjectState* connectToId = connectionData.Get ("connectToId");
        if (routingElementId == nullptr || connectToId == nullptr) {
            connectionResults (CreateErrorResponse (APIERR_BADPARS, "Missing 'routingElementId' or 'connectToId' parameter."));
            continue;
        }

        ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (Adapter::UniqueID (GetGuidFromObjectState (*routingElementId)));
        if (routingElement.IsErr ()) {
            connectionResults (CreateErrorResponse (routingElement.UnwrapErr ().kind, "Failed to get the routing element."));
            continue;
        }

        changeReporter.Add (GetGuidFromObjectState (*routingElementId));
        changeReporter.Add (GetGuidFromObjectState (*connectToId));

        // Archicad 27 connects through RoutingElement::Modifier::Connect, which reports no result.
        std::optional<ACAPI::Error> connectionError;
        ACAPI::Result<void> modifyResult = routingElement->Modify ([&](RoutingElement::Modifier& modifier) {
            ACAPI::Result<void> result = modifier.Connect (Adapter::UniqueID (GetGuidFromObjectState (*connectToId)));
            if (result.IsErr ()) {
                connectionError = result.UnwrapErr ();
            }
        }, "Connect MEP Elements");

        if (connectionError.has_value ()) {
            connectionResults (CreateErrorResponse (connectionError->kind, GetMEPConnectionFailureMessage (routingElement, GetGuidFromObjectState (*connectToId), *connectionError)));
            continue;
        }
        if (modifyResult.IsErr ()) {
            connectionResults (CreateErrorResponse (modifyResult.UnwrapErr ().kind, "Failed to connect the elements."));
            continue;
        }

        changeReporter.MarkChanged (GetGuidFromObjectState (*routingElementId));
        connectionResults (GS::ObjectState ());
    }

    changeReporter.Report ();

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

CheckMEPPortConnectabilityCommand::CheckMEPPortConnectabilityCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CheckMEPPortConnectabilityCommand::GetName () const
{
    return "CheckMEPPortConnectability";
}

GS::Optional<GS::UniString> CheckMEPPortConnectabilityCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "portPairs": {
                "type": "array",
                "description": "The pairs of ports to check.",
                "items": {
                    "$ref": "#/MEPPortPair"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "portPairs"
        ]
    })";
}

GS::Optional<GS::UniString> CheckMEPPortConnectabilityCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "results": {
                "type": "array",
                "description": "The result for each pair of ports, in the order of the input.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/MEPPortConnectability"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "results"
        ]
    })";
}

GS::ObjectState CheckMEPPortConnectabilityCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> portPairs;
    if (!parameters.Get ("portPairs", portPairs)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'portPairs' parameter.");
    }

    GS::ObjectState response;
    const auto& results = response.AddList<GS::ObjectState> ("results");

    for (const GS::ObjectState& portPair : portPairs) {
        GS::UniString portIdStr;
        GS::UniString otherPortIdStr;
        if (!portPair.Get ("portId", portIdStr) || !portPair.Get ("otherPortId", otherPortIdStr)) {
            results (CreateErrorResponse (APIERR_BADPARS, "Missing 'portId' or 'otherPortId' parameter."));
            continue;
        }

        const ACAPI::MEP::UniqueID otherPortId = Adapter::UniqueID (APIGuidFromString (otherPortIdStr.ToCStr ()));
        ACAPI::Result<Port> port = Port::Get (Adapter::UniqueID (APIGuidFromString (portIdStr.ToCStr ())));
        ACAPI::Result<Port> otherPort = Port::Get (otherPortId);
        if (port.IsErr () || !port->Exists () || otherPort.IsErr () || !otherPort->Exists ()) {
            results (CreateErrorResponse (APIERR_BADID, "The port given in 'portId' or 'otherPortId' was not found."));
            continue;
        }

        // Ports of two domains never connect, not even logically (the DevKit's
        // IsPhysicallyConnectable); Archicad 30 answers such a pair with an error
        // instead of false (#3875), so the domains are compared first.
        if (port->GetDomain () != otherPort->GetDomain ()) {
            results (GS::ObjectState ("isConnectable", false));
            continue;
        }

#ifdef ServerMainVers_2800
        ACAPI::Result<bool> isConnectable = port->IsPhysicallyConnectable (otherPortId);
#else
        ACAPI::Result<bool> isConnectable = port->IsConnectable (otherPortId);
#endif
        if (isConnectable.IsErr ()) {
            results (CreateErrorResponse (isConnectable.UnwrapErr ().kind, "Failed to check whether the ports can be connected."));
            continue;
        }

        results (GS::ObjectState ("isConnectable", isConnectable.Unwrap ()));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

GetMEPPreferenceTablesCommand::GetMEPPreferenceTablesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPPreferenceTablesCommand::GetName () const
{
    return "GetMEPPreferenceTables";
}

GS::Optional<GS::UniString> GetMEPPreferenceTablesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "domain": {
                "$ref": "#/MEPPreferenceTableDomain",
                "description": "The MEP domain of the segment preference tables."
            },
            "includeFittingTables": {
                "type": "boolean",
                "description": "Also return the elbow, branch and transition preference tables. Defaults to false. Ignored for the CableCarrier domain."
            }
        },
        "additionalProperties": false,
        "required": ["domain"]
    })";
}

GS::Optional<GS::UniString> GetMEPPreferenceTablesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "tables": {
                "type": "array",
                "description": "The circular segment preference tables of the domain. Empty for the CableCarrier domain.",
                "items": {
                    "$ref": "#/MEPPreferenceTable"
                }
            },
            "rectangularTables": {
                "type": "array",
                "description": "The rectangular segment preference tables of the Ventilation domain.",
                "items": {
                    "$ref": "#/MEPValuePreferenceTable"
                }
            },
            "cableCarrierTables": {
                "type": "array",
                "description": "The segment preference tables of the CableCarrier domain.",
                "items": {
                    "$ref": "#/MEPValuePreferenceTable"
                }
            },
            "referenceSet": {
                "$ref": "#/MEPReferenceSet",
                "description": "The reference set of the Piping or Ventilation domain. Not returned for the CableCarrier domain."
            },
            "angleSet": {
                "$ref": "#/MEPAngleSet",
                "description": "Available from Archicad 29."
            },
            "elbowTables": {
                "type": "array",
                "description": "The elbow preference tables of the domain. Only when includeFittingTables is true.",
                "items": {
                    "$ref": "#/MEPElbowPreferenceTable"
                }
            },
            "branchTables": {
                "type": "array",
                "description": "The branch preference tables of the domain. Only when includeFittingTables is true.",
                "items": {
                    "$ref": "#/MEPBranchPreferenceTable"
                }
            },
            "transitionTables": {
                "type": "array",
                "description": "The transition preference tables of the domain. Only when includeFittingTables is true, available from Archicad 29.",
                "items": {
                    "$ref": "#/MEPTransitionPreferenceTable"
                }
            }
        },
        "additionalProperties": false,
        "required": ["tables"]
    })";
}

#ifdef ServerMainVers_2800
// The preference table getters return either a plain value, a std::optional or an ACAPI::Result.
// PreferenceTableValueToOptional turns all of them into a std::optional, so a value that cannot
// be read is left out of the response instead of failing the whole table.
// IsEditable returns an ACAPI::Result<void> that is Ok when the table is editable; PreferenceTableIsEditable
// also handles a Result<bool> or a bool, so a read-only table is never reported as editable.
template <typename T, typename = void>
struct IsPreferenceTableResult : std::false_type {};

template <typename T>
struct IsPreferenceTableResult<T, std::void_t<decltype (std::declval<T&> ().IsOk ())>> : std::true_type {};

template <typename T>
struct IsPreferenceTableOptional : std::false_type {};

template <typename T>
struct IsPreferenceTableOptional<std::optional<T>> : std::true_type {};

template <typename T>
static auto PreferenceTableValueToOptional (T&& value)
{
    using ValueT = std::decay_t<T>;
    if constexpr (IsPreferenceTableResult<ValueT>::value) {
        using ResultValueT = std::decay_t<decltype (*value)>;
        return value.IsOk () ? std::optional<ResultValueT> (*value) : std::optional<ResultValueT> ();
    } else if constexpr (IsPreferenceTableOptional<ValueT>::value) {
        return ValueT (std::forward<T> (value));
    } else {
        return std::optional<ValueT> (std::forward<T> (value));
    }
}

template <typename T, typename = void>
struct HasPreferenceTableResultValue : std::false_type {};

template <typename T>
struct HasPreferenceTableResultValue<T, std::enable_if_t<!std::is_void_v<decltype (*std::declval<T&> ())>>> : std::true_type {};

template <typename T>
static bool PreferenceTableIsEditable (T&& isEditable)
{
    using ValueT = std::decay_t<T>;
    if constexpr (std::is_same_v<ValueT, bool>) {
        return isEditable;
    } else if constexpr (HasPreferenceTableResultValue<ValueT>::value) {
        return isEditable.IsOk () && static_cast<bool> (*isEditable);
    } else {
        return isEditable.IsOk ();
    }
}

template <typename T>
static void AddPreferenceTableValue (GS::ObjectState& os, const char* name, T&& value)
{
    const auto optionalValue = PreferenceTableValueToOptional (std::forward<T> (value));
    if (optionalValue.has_value ()) {
        os.Add (name, *optionalValue);
    }
}

// The segmentation lengths of a segment preference table, available from Archicad 29.
template <typename TableT>
static void AddSegmentationLengths (GS::ObjectState& tableOS, const TableT& table)
{
#ifdef ServerMainVers_2900
    AddPreferenceTableValue (tableOS, "useIndividualSegmentLengths", table.GetUseIndividualSegmentLengths ());
    AddPreferenceTableValue (tableOS, "minimumSegmentationLength", table.GetMinimumSegmentationLength ());
    AddPreferenceTableValue (tableOS, "maximumSegmentationLength", table.GetMaximumSegmentationLength ());
#else
    UNUSED_PARAMETER (tableOS);
    UNUSED_PARAMETER (table);
#endif
}

template <typename TableT>
static GS::ObjectState DumpPreferenceTable (const TableT& table, const GS::Guid& tableGuid)
{
    GS::ObjectState tableOS;
    tableOS.Add ("guid", tableGuid.ToUniString ());
    AddPreferenceTableValue (tableOS, "name", table.GetName ());
    tableOS.Add ("isEditable", PreferenceTableIsEditable (table.IsEditable ()));
    AddSegmentationLengths (tableOS, table);
    const auto& rows = tableOS.AddList<GS::ObjectState> ("rows");
    const uint32_t size = table.GetSize ();
    for (uint32_t i = 0; i < size; ++i) {
        auto rowDiameter = table.GetDiameter (i);
        auto rowReferenceId = table.GetReferenceId (i);
        if (rowDiameter.IsErr () || rowReferenceId.IsErr ()) {
            continue;
        }
        GS::ObjectState rowOS ("index", static_cast<Int32> (i));
        rowOS.Add ("referenceId", static_cast<Int32> (*rowReferenceId));
        rowOS.Add ("diameter", *rowDiameter);
        AddPreferenceTableValue (rowOS, "wallThickness", table.GetWallThickness (i));
        auto rowDescription = table.GetDescription (i);
        if (rowDescription.IsOk ()) {
            rowOS.Add ("description", *rowDescription);
        }
        AddPreferenceTableValue (rowOS, "isValid", table.IsRowValid (i));
        rows (rowOS);
    }
    return tableOS;
}

// Rectangular duct and cable carrier segment preference tables are a list of sizes (values) with a description.
template <typename TableT>
static GS::ObjectState DumpValuePreferenceTable (const TableT& table, const GS::Guid& tableGuid)
{
    GS::ObjectState tableOS;
    tableOS.Add ("guid", tableGuid.ToUniString ());
    AddPreferenceTableValue (tableOS, "name", table.GetName ());
    tableOS.Add ("isEditable", PreferenceTableIsEditable (table.IsEditable ()));
    AddSegmentationLengths (tableOS, table);
    const auto& rows = tableOS.AddList<GS::ObjectState> ("rows");
    const uint32_t size = static_cast<uint32_t> (PreferenceTableValueToOptional (table.GetSize ()).value_or (0));
    for (uint32_t i = 0; i < size; ++i) {
        const auto value = PreferenceTableValueToOptional (table.GetValue (i));
        if (!value.has_value ()) {
            continue;
        }
        GS::ObjectState rowOS ("index", static_cast<Int32> (i));
        rowOS.Add ("value", *value);
        AddPreferenceTableValue (rowOS, "description", table.GetDescription (i));
        rows (rowOS);
    }
    return tableOS;
}

static void AddRowDescription (GS::ObjectState& rowOS, const ACAPI::Result<GS::UniString>& description)
{
    if (description.IsOk ()) {
        rowOS.Add ("description", *description);
    }
}

template <typename TableT>
static GS::ObjectState DumpElbowPreferenceTable (const TableT& table, const GS::Guid& tableGuid)
{
    GS::ObjectState tableOS;
    tableOS.Add ("guid", tableGuid.ToUniString ());
    tableOS.Add ("name", table.GetName ());
    tableOS.Add ("isEditable", PreferenceTableIsEditable (table.IsEditable ()));
    const auto& rows = tableOS.AddList<GS::ObjectState> ("rows");
    for (uint32_t i = 0; i < table.GetSize (); ++i) {
        auto referenceId = table.GetReferenceId (i);
        auto diameter = table.GetDiameter (i);
        auto radius = table.GetRadius (i);
        if (referenceId.IsErr () || diameter.IsErr () || radius.IsErr ()) {
            continue;
        }
        GS::ObjectState rowOS ("index", static_cast<Int32> (i));
        rowOS.Add ("referenceId", static_cast<Int32> (*referenceId));
#ifdef ServerMainVers_2900
        auto angle = table.GetAngle (i);
        if (angle.IsOk ()) {
            rowOS.Add ("angle", *angle);
        }
#endif
        rowOS.Add ("diameter", *diameter);
        rowOS.Add ("radius", *radius);
        AddRowDescription (rowOS, table.GetDescription (i));
        AddPreferenceTableValue (rowOS, "isValid", table.IsRowValid (i));
        rows (rowOS);
    }
    return tableOS;
}

template <typename TableT>
static GS::ObjectState DumpBranchPreferenceTable (const TableT& table, const GS::Guid& tableGuid)
{
    GS::ObjectState tableOS;
    tableOS.Add ("guid", tableGuid.ToUniString ());
    tableOS.Add ("name", table.GetName ());
    tableOS.Add ("isEditable", PreferenceTableIsEditable (table.IsEditable ()));
    const auto& rows = tableOS.AddList<GS::ObjectState> ("rows");
    for (uint32_t i = 0; i < table.GetSize (); ++i) {
        auto mainAxisReferenceId = table.GetMainAxisReferenceId (i);
        auto branchAxisReferenceId = table.GetBranchAxisReferenceId (i);
        auto mainAxisDiameter = table.GetMainAxisDiameter (i);
        auto branchAxisDiameter = table.GetBranchAxisDiameter (i);
        auto length = table.GetLength (i);
        auto branchOffset = table.GetBranchOffset (i);
        auto connectionLength = table.GetConnectionLength (i);
        if (mainAxisReferenceId.IsErr () || branchAxisReferenceId.IsErr () || mainAxisDiameter.IsErr () || branchAxisDiameter.IsErr () ||
            length.IsErr () || branchOffset.IsErr () || connectionLength.IsErr ()) {
            continue;
        }
        GS::ObjectState rowOS ("index", static_cast<Int32> (i));
        rowOS.Add ("mainAxisReferenceId", static_cast<Int32> (*mainAxisReferenceId));
        rowOS.Add ("branchAxisReferenceId", static_cast<Int32> (*branchAxisReferenceId));
#ifdef ServerMainVers_2900
        auto branchAxisAngle = table.GetBranchAxisAngle (i);
        if (branchAxisAngle.IsOk ()) {
            rowOS.Add ("branchAxisAngle", *branchAxisAngle);
        }
#endif
        rowOS.Add ("mainAxisDiameter", *mainAxisDiameter);
        rowOS.Add ("branchAxisDiameter", *branchAxisDiameter);
        rowOS.Add ("length", *length);
        rowOS.Add ("branchOffset", *branchOffset);
        rowOS.Add ("connectionLength", *connectionLength);
        AddRowDescription (rowOS, table.GetDescription (i));
        AddPreferenceTableValue (rowOS, "isValid", table.IsRowValid (i));
        rows (rowOS);
    }
    return tableOS;
}

#ifdef ServerMainVers_2900
template <typename TableT>
static GS::ObjectState DumpTransitionPreferenceTable (const TableT& table, const GS::Guid& tableGuid)
{
    GS::ObjectState tableOS;
    tableOS.Add ("guid", tableGuid.ToUniString ());
    tableOS.Add ("name", table.GetName ());
    tableOS.Add ("isEditable", PreferenceTableIsEditable (table.IsEditable ()));
    const auto& rows = tableOS.AddList<GS::ObjectState> ("rows");
    for (uint32_t i = 0; i < table.GetSize (); ++i) {
        auto beginReferenceId = table.GetBeginReferenceId (i);
        auto endReferenceId = table.GetEndReferenceId (i);
        auto beginDiameter = table.GetBeginDiameter (i);
        auto endDiameter = table.GetEndDiameter (i);
        if (beginReferenceId.IsErr () || endReferenceId.IsErr () || beginDiameter.IsErr () || endDiameter.IsErr ()) {
            continue;
        }
        GS::ObjectState rowOS ("index", static_cast<Int32> (i));
        rowOS.Add ("beginReferenceId", static_cast<Int32> (*beginReferenceId));
        rowOS.Add ("endReferenceId", static_cast<Int32> (*endReferenceId));
        rowOS.Add ("beginDiameter", *beginDiameter);
        rowOS.Add ("endDiameter", *endDiameter);
        // Pipe transitions are defined by their length, duct transitions by their angle.
        if constexpr (std::is_same_v<TableT, PipeTransitionPreferenceTable>) {
            auto length = table.GetLength (i);
            if (length.IsOk ()) {
                rowOS.Add ("length", *length);
            }
        } else {
            auto angle = table.GetAngle (i);
            if (angle.IsOk ()) {
                rowOS.Add ("angle", *angle);
            }
        }
        AddRowDescription (rowOS, table.GetDescription (i));
        AddPreferenceTableValue (rowOS, "isValid", table.IsRowValid (i));
        rows (rowOS);
    }
    return tableOS;
}

static GS::ObjectState DumpAngleSet (const AngleSetBase& angleSet)
{
    GS::ObjectState angleSetOS;
    angleSetOS.Add ("name", angleSet.GetName ());
    angleSetOS.Add ("isEditable", PreferenceTableIsEditable (angleSet.IsEditable ()));
    const auto& angles = angleSetOS.AddList<double> ("angles");
    const auto& angleDetails = angleSetOS.AddList<GS::ObjectState> ("angleDetails");
    for (uint32_t i = 0; i < angleSet.GetSize (); ++i) {
        auto angle = angleSet.GetAngle (i);
        if (angle.IsOk ()) {
            angles (*angle);
            GS::ObjectState angleOS ("angle", *angle);
            AddPreferenceTableValue (angleOS, "isDefined", angleSet.IsAngleDefined (i));
            angleDetails (angleOS);
        }
    }
    return angleSetOS;
}
#endif

static GS::ObjectState DumpReferenceSet (const ReferenceSetBase& referenceSet)
{
    GS::ObjectState referenceSetOS;
    referenceSetOS.Add ("name", referenceSet.GetName ());
    referenceSetOS.Add ("isEditable", PreferenceTableIsEditable (referenceSet.IsEditable ()));
    const auto& referenceIds = referenceSetOS.AddList<Int32> ("referenceIds");
    const auto& referenceIdDetails = referenceSetOS.AddList<GS::ObjectState> ("referenceIdDetails");
    for (uint32_t i = 0; i < referenceSet.GetSize (); ++i) {
        auto referenceId = referenceSet.GetReferenceId (i);
        if (referenceId.IsOk ()) {
            referenceIds (static_cast<Int32> (*referenceId));
            GS::ObjectState referenceIdOS ("referenceId", static_cast<Int32> (*referenceId));
            AddPreferenceTableValue (referenceIdOS, "isDefined", referenceSet.IsReferenceIdDefined (i));
            referenceIdDetails (referenceIdOS);
        }
    }
    return referenceSetOS;
}

// Adds the tables of a preference table container as a list. TableT::Get gives the table of an id.
template <typename TableT, typename ContainerResultT, typename DumpFunc>
static void AddPreferenceTables (GS::ObjectState& response, const char* listName, const ContainerResultT& container, const DumpFunc& dump)
{
    const auto& tables = response.AddList<GS::ObjectState> (listName);
    if (container.IsErr ()) {
        return;
    }
    for (const auto& id : container->GetPreferenceTables ()) {
        auto table = TableT::Get (id);
        if (table.IsOk ()) {
            tables (dump (*table, id.GetGuid ()));
        }
    }
}

GS::ObjectState GetMEPPreferenceTablesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString domainStr;
    parameters.Get ("domain", domainStr);
    const std::optional<Domain> domain = DomainFromString (domainStr);
    if (!domain.has_value ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid MEP domain: " + domainStr);
    }
    bool includeFittingTables = false;
    parameters.Get ("includeFittingTables", includeFittingTables);

    GS::ObjectState response;
    const auto& tables = response.AddList<GS::ObjectState> ("tables");
    const auto dumpValueTable = [] (const auto& table, const GS::Guid& guid) { return DumpValuePreferenceTable (table, guid); };

    // Cable carriers have no circular tables, reference set or fitting tables, only their own segment tables.
    if (*domain == Domain::CableCarrier) {
        auto container = GetCableCarrierSegmentPreferenceTableContainer ();
        if (container.IsErr ()) {
            return CreateErrorResponse (APIERR_GENERAL, GS::UniString ("Failed to get the cable carrier segment preference table container: ") + container.UnwrapErr ().text.c_str ());
        }
        AddPreferenceTables<CableCarrierSegmentPreferenceTable> (response, "cableCarrierTables", container, dumpValueTable);
        return response;
    }

    const auto dumpElbow = [] (const auto& table, const GS::Guid& guid) { return DumpElbowPreferenceTable (table, guid); };
    const auto dumpBranch = [] (const auto& table, const GS::Guid& guid) { return DumpBranchPreferenceTable (table, guid); };
#ifdef ServerMainVers_2900
    const auto dumpTransition = [] (const auto& table, const GS::Guid& guid) { return DumpTransitionPreferenceTable (table, guid); };
#endif

    if (*domain == Domain::Piping) {
        auto container = GetPipeSegmentPreferenceTableContainer ();
        if (container.IsErr ()) {
            return CreateErrorResponse (APIERR_GENERAL, GS::UniString ("Failed to get the pipe segment preference table container: ") + container.UnwrapErr ().text.c_str ());
        }
        for (const auto& id : container->GetPreferenceTables ()) {
            auto table = PipeSegmentPreferenceTable::Get (id);
            if (table.IsOk ()) {
                tables (DumpPreferenceTable (*table, id.GetGuid ()));
            }
        }

        auto referenceSet = GetPipeReferenceSet ();
        response.Add ("referenceSet", referenceSet.IsOk () && referenceSet->Exists () ? DumpReferenceSet (*referenceSet) : GS::ObjectState ("name", GS::UniString (), "referenceIds", GS::Array<Int32> ()));
#ifdef ServerMainVers_2900
        auto angleSet = GetPipeAngleSet ();
        if (angleSet.IsOk () && angleSet->Exists ()) {
            response.Add ("angleSet", DumpAngleSet (*angleSet));
        }
#endif
        if (includeFittingTables) {
            AddPreferenceTables<PipeElbowPreferenceTable> (response, "elbowTables", GetPipeElbowPreferenceTableContainer (), dumpElbow);
            AddPreferenceTables<PipeBranchPreferenceTable> (response, "branchTables", GetPipeBranchPreferenceTableContainer (), dumpBranch);
#ifdef ServerMainVers_2900
            AddPreferenceTables<PipeTransitionPreferenceTable> (response, "transitionTables", GetPipeTransitionPreferenceTableContainer (), dumpTransition);
#endif
        }
    } else {
        auto container = GetDuctSegmentPreferenceTableContainer ();
        if (container.IsErr ()) {
            return CreateErrorResponse (APIERR_GENERAL, GS::UniString ("Failed to get the duct segment preference table container: ") + container.UnwrapErr ().text.c_str ());
        }
        for (const auto& id : container->GetPreferenceTables ()) {
            auto table = DuctCircularSegmentPreferenceTable::Get (id);
            if (table.IsOk ()) {
                tables (DumpPreferenceTable (*table, id.GetGuid ()));
            }
        }
        // The rectangular tables are in the same container; DuctRectangularSegmentPreferenceTable::Get picks them.
        AddPreferenceTables<DuctRectangularSegmentPreferenceTable> (response, "rectangularTables", container, dumpValueTable);

        auto referenceSet = GetDuctReferenceSet ();
        response.Add ("referenceSet", referenceSet.IsOk () && referenceSet->Exists () ? DumpReferenceSet (*referenceSet) : GS::ObjectState ("name", GS::UniString (), "referenceIds", GS::Array<Int32> ()));
#ifdef ServerMainVers_2900
        auto angleSet = GetDuctAngleSet ();
        if (angleSet.IsOk () && angleSet->Exists ()) {
            response.Add ("angleSet", DumpAngleSet (*angleSet));
        }
#endif
        if (includeFittingTables) {
            AddPreferenceTables<DuctElbowPreferenceTable> (response, "elbowTables", GetDuctElbowPreferenceTableContainer (), dumpElbow);
            AddPreferenceTables<DuctBranchPreferenceTable> (response, "branchTables", GetDuctBranchPreferenceTableContainer (), dumpBranch);
#ifdef ServerMainVers_2900
            AddPreferenceTables<DuctTransitionPreferenceTable> (response, "transitionTables", GetDuctTransitionPreferenceTableContainer (), dumpTransition);
#endif
        }
    }

    return response;
}
#else
GS::ObjectState GetMEPPreferenceTablesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
}
#endif

ModifyMEPPreferenceTablesCommand::ModifyMEPPreferenceTablesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyMEPPreferenceTablesCommand::GetName () const
{
    return "ModifyMEPPreferenceTables";
}

GS::Optional<GS::UniString> ModifyMEPPreferenceTablesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "domain": {
                "$ref": "#/MEPPreferenceTableDomain",
                "description": "The MEP domain of the segment preference tables."
            },
            "tablesToAdd": {
                "type": "array",
                "description": "New tables to add to the domain, before the other changes.",
                "items": {
                    "$ref": "#/MEPPreferenceTableAddition"
                }
            },
            "tables": {
                "type": "array",
                "description": "The tables of the domain to change, in the shape GetMEPPreferenceTables returns them. Each table is changed in one undoable step.",
                "items": {
                    "$ref": "#/MEPPreferenceTableChange"
                }
            },
            "tablesToDelete": {
                "type": "array",
                "description": "The guids of the tables of the domain to delete, after the other table changes.",
                "items": {
                    "type": "string"
                }
            },
            "referenceIdsToAdd": {
                "type": "array",
                "description": "Reference ids (nominal sizes, e.g. DN 25, 50, 100) to add to the reference set of the Piping or Ventilation domain, first, before the tables are added and changed. A circular segment table has a row for each reference id, so a project with an empty reference set needs them before a pipe or circular duct can be sized by a table. An id already in the set is kept. The set is read back: an id missing from it after the call is a failed result.",
                "items": {
                    "$ref": "#/MEPReferenceId"
                }
            },
            "referenceIdsToDelete": {
                "type": "array",
                "description": "Reference ids to delete from the reference set of the Piping or Ventilation domain.",
                "items": {
                    "$ref": "#/MEPReferenceId"
                }
            },
            "anglesToAdd": {
                "type": "array",
                "description": "Angles in degrees, between 1 and 90, to add to the angle set of the Piping or Ventilation domain, so that elbow and branch rows can have them. They are added before the tables are changed. Available from Archicad 29.",
                "items": {
                    "type": "number"
                }
            },
            "anglesToDelete": {
                "type": "array",
                "description": "Angles to delete from the angle set of the Piping or Ventilation domain, as GetMEPPreferenceTables returns them. Available from Archicad 29.",
                "items": {
                    "type": "number"
                }
            }
        },
        "additionalProperties": false,
        "required": ["domain"]
    })";
}

GS::Optional<GS::UniString> ModifyMEPPreferenceTablesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "addedTables": {
                "type": "array",
                "description": "One item for each item of tablesToAdd: the guid of the new table, or the error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/MEPAddedPreferenceTableId"
                        },
                        {
                            "$ref": "#/FailedExecutionResult"
                        }
                    ]
                }
            },
            "tables": {
                "$ref": "#/ExecutionResults",
                "description": "One result for each item of tables."
            },
            "deletedTables": {
                "$ref": "#/ExecutionResults",
                "description": "One result for each item of tablesToDelete."
            },
            "referenceSet": {
                "$ref": "#/ExecutionResult",
                "description": "Only when referenceIdsToDelete is given."
            },
            "addedReferenceIds": {
                "$ref": "#/ExecutionResult",
                "description": "Only when referenceIdsToAdd is given."
            },
            "addedAngles": {
                "$ref": "#/ExecutionResult",
                "description": "Only when anglesToAdd is given."
            },
            "angleSet": {
                "$ref": "#/ExecutionResult",
                "description": "Only when anglesToDelete is given."
            }
        },
        "additionalProperties": false,
        "required": ["addedTables", "tables", "deletedTables"]
    })";
}

#ifdef ServerMainVers_2800
template <typename TableT>
constexpr bool IsCircularSegmentPreferenceTable = std::is_same_v<TableT, PipeSegmentPreferenceTable> || std::is_same_v<TableT, DuctCircularSegmentPreferenceTable>;

template <typename TableT>
constexpr bool IsValuePreferenceTable = std::is_same_v<TableT, DuctRectangularSegmentPreferenceTable> || std::is_same_v<TableT, CableCarrierSegmentPreferenceTable>;

template <typename TableT>
constexpr bool IsElbowPreferenceTable = std::is_same_v<TableT, PipeElbowPreferenceTable> || std::is_same_v<TableT, DuctElbowPreferenceTable>;

template <typename TableT>
constexpr bool IsBranchPreferenceTable = std::is_same_v<TableT, PipeBranchPreferenceTable> || std::is_same_v<TableT, DuctBranchPreferenceTable>;

// The row values ModifyMEPPreferenceTables can set; which of them belong to a table depends on its kind.
static const char* const PreferenceRowValueKeys[] = {
    "diameter", "wallThickness", "value", "radius", "mainAxisDiameter", "branchAxisDiameter", "length",
    "branchOffset", "connectionLength", "beginDiameter", "endDiameter", "angle", "description"
};

template <typename TableT>
static bool IsPreferenceRowValueOfTable (const GS::UniString& key)
{
    if (key == "description") {
        return true;
    }
    if constexpr (IsCircularSegmentPreferenceTable<TableT>) {
        return key == "diameter" || key == "wallThickness";
    } else if constexpr (IsValuePreferenceTable<TableT>) {
        return key == "value";
    } else if constexpr (IsElbowPreferenceTable<TableT>) {
        return key == "diameter" || key == "radius";
    } else if constexpr (IsBranchPreferenceTable<TableT>) {
        return key == "mainAxisDiameter" || key == "branchAxisDiameter" || key == "length" || key == "branchOffset" || key == "connectionLength";
    } else {
#ifdef ServerMainVers_2900
        // Pipe transitions are defined by their length, duct transitions by their angle.
        if constexpr (std::is_same_v<TableT, PipeTransitionPreferenceTable>) {
            return key == "beginDiameter" || key == "endDiameter" || key == "length";
        } else {
            return key == "beginDiameter" || key == "endDiameter" || key == "angle";
        }
#else
        return false;
#endif
    }
}

// Follows where the rows of a preference table move while it is modified, so that every row index given
// refers to the table before the call: deleting a row moves the rows after it up, and setting the value of
// a rectangular duct or cable carrier row can move it, since these tables keep their rows ordered by value.
class PreferenceTableRowIndices
{
public:
    explicit PreferenceTableRowIndices (uint32_t size)
    {
        for (uint32_t i = 0; i < size; ++i) {
            indices.push_back (i);
        }
    }

    uint32_t Current (uint32_t originalIndex) const
    {
        return indices[originalIndex];
    }

    void Moved (uint32_t from, uint32_t to)
    {
        for (uint32_t& index : indices) {
            if (index == from) {
                index = to;
            } else if (from < to && index > from && index <= to) {
                --index;
            } else if (to < from && index >= to && index < from) {
                ++index;
            }
        }
    }

    void Deleted (uint32_t deletedIndex)
    {
        for (uint32_t& index : indices) {
            if (index > deletedIndex) {
                --index;
            }
        }
    }

private:
    std::vector<uint32_t> indices;
};

struct PreferenceTableModifyError {
    GSErrCode code;
    GS::UniString message;
};

static GS::UniString PreferenceRowText (Int32 index)
{
    return " of row " + GS::ValueToUniString (index);
}

// Sets the value of a rectangular duct or cable carrier row unless an earlier change failed. The row can
// move, since these tables keep their rows ordered by value; gives its new index.
template <typename ModifierT>
static std::optional<uint32_t> SetPreferenceRowValue (ModifierT& modifier, uint32_t index, double value, const GS::UniString& what, std::optional<PreferenceTableModifyError>& error)
{
    if (error.has_value ()) {
        return std::nullopt;
    }
    ACAPI::Result<uint32_t> newIndex = modifier.SetValue (index, value);
    if (newIndex.IsErr ()) {
        error = PreferenceTableModifyError { newIndex.UnwrapErr ().kind, "Failed to " + what + "." };
        return std::nullopt;
    }
    return *newIndex;
}

// Changes one preference table: its name, segmentation lengths, the values of its rows, deletes rows and,
// in rectangular duct and cable carrier tables, adds rows. Everything is checked before the table is
// changed, in one undoable step.
template <typename TableT>
static GS::ObjectState ModifyPreferenceTable (TableT& table, const GS::ObjectState& tableData)
{
    if (!PreferenceTableIsEditable (table.IsEditable ())) {
        return CreateFailedExecutionResult (APIERR_NOACCESSRIGHT, "The preference table is not editable.");
    }

    const uint32_t size = static_cast<uint32_t> (PreferenceTableValueToOptional (table.GetSize ()).value_or (0));
    GS::Array<GS::ObjectState> rowsData;
    tableData.Get ("rows", rowsData);
    std::vector<bool> isRowGiven (size, false);
    // The wall thickness of a circular segment row is set by its reference id.
    std::vector<uint32_t> referenceIds (size, 0);
    for (const GS::ObjectState& rowData : rowsData) {
        Int32 index = -1;
        rowData.Get ("index", index);
        if (index < 0 || static_cast<uint32_t> (index) >= size) {
            return CreateFailedExecutionResult (APIERR_BADINDEX, "The table has no row " + GS::ValueToUniString (index) + ".");
        }
        if (isRowGiven[index]) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Row " + GS::ValueToUniString (index) + " is given more than once.");
        }
        isRowGiven[index] = true;
        bool deleteRow = false;
        rowData.Get ("delete", deleteRow);
        for (const char* key : PreferenceRowValueKeys) {
            if (!rowData.Contains (key)) {
                continue;
            }
            if (!IsPreferenceRowValueOfTable<TableT> (key)) {
                // The elbow tables return the angle of their rows, but it cannot be set.
                if constexpr (IsElbowPreferenceTable<TableT>) {
                    if (GS::UniString (key) == "angle") {
                        continue;
                    }
                }
                return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString ("The row value '") + key + "' does not belong to this kind of preference table.");
            }
            if (deleteRow) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "Row " + GS::ValueToUniString (index) + " is deleted, so it cannot get new values.");
            }
        }
        if constexpr (IsCircularSegmentPreferenceTable<TableT>) {
            if (rowData.Contains ("wallThickness")) {
                auto referenceId = table.GetReferenceId (static_cast<uint32_t> (index));
                if (referenceId.IsErr ()) {
                    return CreateFailedExecutionResult (referenceId.UnwrapErr ().kind, "Failed to get the reference id" + PreferenceRowText (index) + ".");
                }
                referenceIds[index] = *referenceId;
            }
        }
    }

    double minimumSegmentationLength = 0.0;
    double maximumSegmentationLength = 0.0;
    const bool hasMinimumSegmentationLength = tableData.Get ("minimumSegmentationLength", minimumSegmentationLength);
    const bool hasMaximumSegmentationLength = tableData.Get ("maximumSegmentationLength", maximumSegmentationLength);
    const bool hasSegmentationLengths = hasMinimumSegmentationLength || hasMaximumSegmentationLength || tableData.Contains ("useIndividualSegmentLengths");
    if (hasSegmentationLengths) {
        if constexpr (IsCircularSegmentPreferenceTable<TableT> || IsValuePreferenceTable<TableT>) {
#ifdef ServerMainVers_2900
            // Both lengths are set together, so a missing one keeps its current value.
            if (hasMinimumSegmentationLength != hasMaximumSegmentationLength) {
                const auto currentLength = hasMinimumSegmentationLength
                    ? PreferenceTableValueToOptional (table.GetMaximumSegmentationLength ())
                    : PreferenceTableValueToOptional (table.GetMinimumSegmentationLength ());
                if (!currentLength.has_value ()) {
                    return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to get the current segmentation lengths; give both the minimum and the maximum.");
                }
                (hasMinimumSegmentationLength ? maximumSegmentationLength : minimumSegmentationLength) = *currentLength;
            }
#else
            return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "The segmentation lengths are available from Archicad 29.");
#endif
        } else {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Only segment preference tables have segmentation lengths.");
        }
    }

    GS::Array<GS::ObjectState> newRowsData;
    tableData.Get ("newRows", newRowsData);
    if constexpr (!IsValuePreferenceTable<TableT>) {
        if (!newRowsData.IsEmpty ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Rows can only be added to rectangular duct and cable carrier segment tables.");
        }
    }

    std::optional<PreferenceTableModifyError> error;
    // Calls a setter unless an earlier one failed, and keeps the first error.
    const auto call = [&] (const GS::UniString& what, const auto& setter) {
        if (!error.has_value ()) {
            const std::optional<GSErrCode> callError = GetErrorOfCall (setter);
            if (callError.has_value ()) {
                error = PreferenceTableModifyError { *callError, "Failed to " + what + "." };
            }
        }
    };
    PreferenceTableRowIndices rowIndices (size);
    ACAPI::Result<void> modifyResult = table.Modify ([&] (typename TableT::Modifier& modifier) {
        GS::UniString name;
        if (tableData.Get ("name", name)) {
            call ("set the name of the table", [&] () { return modifier.SetName (name); });
        }
        if constexpr (IsCircularSegmentPreferenceTable<TableT> || IsValuePreferenceTable<TableT>) {
#ifdef ServerMainVers_2900
            bool useIndividualSegmentLengths = false;
            if (tableData.Get ("useIndividualSegmentLengths", useIndividualSegmentLengths)) {
                call ("set whether the table uses individual segment lengths", [&] () { return modifier.SetUseIndividualSegmentLengths (useIndividualSegmentLengths); });
            }
            if (hasMinimumSegmentationLength || hasMaximumSegmentationLength) {
                call ("set the segmentation lengths", [&] () { return modifier.SetSegmentationLengths (minimumSegmentationLength, maximumSegmentationLength); });
            }
#endif
        }

        // New values first, then the deletions, so that the indices of the deleted rows can be followed.
        for (const GS::ObjectState& rowData : rowsData) {
            Int32 originalIndex = 0;
            rowData.Get ("index", originalIndex);
            bool deleteRow = false;
            rowData.Get ("delete", deleteRow);
            if (deleteRow) {
                continue;
            }
            const GS::UniString rowText = PreferenceRowText (originalIndex);
            uint32_t index = rowIndices.Current (static_cast<uint32_t> (originalIndex));
            double number = 0.0;
            if constexpr (IsCircularSegmentPreferenceTable<TableT>) {
                if (rowData.Get ("diameter", number)) {
                    call ("set the diameter" + rowText, [&] () { return modifier.SetDiameter (index, number); });
                }
                if (rowData.Get ("wallThickness", number)) {
                    const uint32_t referenceId = referenceIds[originalIndex];
#ifdef ServerMainVers_2900
                    call ("set the wall thickness" + rowText, [&] () { return modifier.SetWallThicknessByKey (referenceId, number); });
#else
                    call ("set the wall thickness" + rowText, [&] () { return modifier.SetWallThicknessByReferenceId (referenceId, number); });
#endif
                }
            } else if constexpr (IsValuePreferenceTable<TableT>) {
                if (rowData.Get ("value", number)) {
                    const std::optional<uint32_t> newIndex = SetPreferenceRowValue (modifier, index, number, "set the value" + rowText, error);
                    if (newIndex.has_value ()) {
                        rowIndices.Moved (index, *newIndex);
                        index = *newIndex;
                    }
                }
            } else if constexpr (IsElbowPreferenceTable<TableT>) {
                if (rowData.Get ("diameter", number)) {
                    call ("set the diameter" + rowText, [&] () { return modifier.SetDiameter (index, number); });
                }
                if (rowData.Get ("radius", number)) {
                    call ("set the radius" + rowText, [&] () { return modifier.SetRadius (index, number); });
                }
            } else if constexpr (IsBranchPreferenceTable<TableT>) {
                if (rowData.Get ("mainAxisDiameter", number)) {
                    call ("set the main axis diameter" + rowText, [&] () { return modifier.SetMainAxisDiameter (index, number); });
                }
                if (rowData.Get ("branchAxisDiameter", number)) {
                    call ("set the branch axis diameter" + rowText, [&] () { return modifier.SetBranchAxisDiameter (index, number); });
                }
                if (rowData.Get ("length", number)) {
                    call ("set the length" + rowText, [&] () { return modifier.SetLength (index, number); });
                }
                if (rowData.Get ("branchOffset", number)) {
                    call ("set the branch offset" + rowText, [&] () { return modifier.SetBranchOffset (index, number); });
                }
                if (rowData.Get ("connectionLength", number)) {
                    call ("set the connection length" + rowText, [&] () { return modifier.SetConnectionLength (index, number); });
                }
            } else {
#ifdef ServerMainVers_2900
                if (rowData.Get ("beginDiameter", number)) {
                    call ("set the begin diameter" + rowText, [&] () { return modifier.SetBeginDiameter (index, number); });
                }
                if (rowData.Get ("endDiameter", number)) {
                    call ("set the end diameter" + rowText, [&] () { return modifier.SetEndDiameter (index, number); });
                }
                if constexpr (std::is_same_v<TableT, PipeTransitionPreferenceTable>) {
                    if (rowData.Get ("length", number)) {
                        call ("set the length" + rowText, [&] () { return modifier.SetLength (index, number); });
                    }
                } else {
                    if (rowData.Get ("angle", number)) {
                        call ("set the angle" + rowText, [&] () { return modifier.SetAngle (index, number); });
                    }
                }
#endif
            }
            GS::UniString description;
            if (rowData.Get ("description", description)) {
                call ("set the description" + rowText, [&] () { return modifier.SetDescription (index, description); });
            }
        }

        for (const GS::ObjectState& rowData : rowsData) {
            bool deleteRow = false;
            rowData.Get ("delete", deleteRow);
            if (!deleteRow || error.has_value ()) {
                continue;
            }
            Int32 originalIndex = 0;
            rowData.Get ("index", originalIndex);
            const GS::UniString what = "delete row " + GS::ValueToUniString (originalIndex);
            const uint32_t index = rowIndices.Current (static_cast<uint32_t> (originalIndex));
            // The circular segment tables, and the elbow tables of Archicad 28, have a fixed row for each
            // reference id, which can only be emptied; the rows of the other tables are removed.
            bool rowsMoved = true;
            if constexpr (IsCircularSegmentPreferenceTable<TableT>) {
                call (what, [&] () { return modifier.EmptyRow (index); });
                rowsMoved = false;
            } else if constexpr (IsValuePreferenceTable<TableT>) {
                call (what, [&] () { return modifier.Delete (index); });
            } else if constexpr (IsElbowPreferenceTable<TableT>) {
#ifdef ServerMainVers_2900
                call (what, [&] () { return modifier.DeleteRow (index); });
#else
                call (what, [&] () { return modifier.EmptyRow (index); });
                rowsMoved = false;
#endif
            } else {
                call (what, [&] () { return modifier.DeleteRow (index); });
            }
            if (rowsMoved && !error.has_value ()) {
                rowIndices.Deleted (index);
            }
        }

        if constexpr (IsValuePreferenceTable<TableT>) {
            for (UIndex i = 0; i < newRowsData.GetSize () && !error.has_value (); ++i) {
                const GS::UniString rowText = " of new row " + GS::ValueToUniString (i);
                ACAPI::Result<uint32_t> addedIndex = modifier.AddNewPreference ();
                if (addedIndex.IsErr ()) {
                    error = PreferenceTableModifyError { addedIndex.UnwrapErr ().kind, "Failed to add new row " + GS::ValueToUniString (i) + "." };
                    break;
                }
                double value = 0.0;
                newRowsData[i].Get ("value", value);
                const std::optional<uint32_t> index = SetPreferenceRowValue (modifier, *addedIndex, value, "set the value" + rowText, error);
                GS::UniString description;
                if (index.has_value () && newRowsData[i].Get ("description", description)) {
                    call ("set the description" + rowText, [&] () { return modifier.SetDescription (*index, description); });
                }
            }
        }
    }, "Modify MEP Preference Table");

    if (error.has_value ()) {
        return CreateFailedExecutionResult (error->code, error->message + " The changes before it may have been made.");
    }
    if (modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, GS::UniString ("Failed to modify the preference table: ") + modifyResult.UnwrapErr ().text.c_str ());
    }
    return CreateSuccessfulExecutionResult ();
}

// Changes the table if the id is one of the container's tables and a table of type TableT; gives nothing otherwise. The
// container is asked first: TableT::Get with the id of a table of another container, e.g. a branch table's id for
// PipeSegmentPreferenceTable, stops Archicad 29 ("Object doesn't exist in Database!", then the fatal "Loading of the
// object failed"). Within a container a table of the other type is fine: Get answers an error (circular and
// rectangular duct segment tables share a container).
template <typename TableT, typename ContainerResultT>
static std::optional<GS::ObjectState> TryModifyPreferenceTable (const ContainerResultT& container, const ACAPI::MEP::UniqueID& id, const GS::ObjectState& tableData)
{
    if (container.IsErr ()) {
        return std::nullopt;
    }
    const auto tableIds = container->GetPreferenceTables ();
    const bool listed = std::any_of (tableIds.begin (), tableIds.end (), [&] (const auto& tableId) { return tableId.GetGuid () == id.GetGuid (); });
    if (!listed) {
        return std::nullopt;
    }
    auto table = TableT::Get (id);
    if (table.IsErr ()) {
        return std::nullopt;
    }
    return ModifyPreferenceTable (*table, tableData);
}

static GS::ObjectState ModifyPreferenceTableOfDomain (Domain domain, const GS::ObjectState& tableData)
{
    GS::UniString guidStr;
    tableData.Get ("guid", guidStr);
    const auto id = Adapter::UniqueID (APIGuidFromString (guidStr.ToCStr ()));

    std::optional<GS::ObjectState> result;
    if (domain == Domain::CableCarrier) {
        result = TryModifyPreferenceTable<CableCarrierSegmentPreferenceTable> (GetCableCarrierSegmentPreferenceTableContainer (), id, tableData);
    } else if (domain == Domain::Piping) {
        result = TryModifyPreferenceTable<PipeSegmentPreferenceTable> (GetPipeSegmentPreferenceTableContainer (), id, tableData);
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<PipeElbowPreferenceTable> (GetPipeElbowPreferenceTableContainer (), id, tableData);
        }
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<PipeBranchPreferenceTable> (GetPipeBranchPreferenceTableContainer (), id, tableData);
        }
#ifdef ServerMainVers_2900
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<PipeTransitionPreferenceTable> (GetPipeTransitionPreferenceTableContainer (), id, tableData);
        }
#endif
    } else {
        result = TryModifyPreferenceTable<DuctCircularSegmentPreferenceTable> (GetDuctSegmentPreferenceTableContainer (), id, tableData);
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<DuctRectangularSegmentPreferenceTable> (GetDuctSegmentPreferenceTableContainer (), id, tableData);
        }
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<DuctElbowPreferenceTable> (GetDuctElbowPreferenceTableContainer (), id, tableData);
        }
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<DuctBranchPreferenceTable> (GetDuctBranchPreferenceTableContainer (), id, tableData);
        }
#ifdef ServerMainVers_2900
        if (!result.has_value ()) {
            result = TryModifyPreferenceTable<DuctTransitionPreferenceTable> (GetDuctTransitionPreferenceTableContainer (), id, tableData);
        }
#endif
    }
    if (!result.has_value ()) {
        return CreateFailedExecutionResult (APIERR_BADID, "'" + guidStr + "' is not a preference table of the domain.");
    }
    return *result;
}

static std::vector<GS::UniString> GetPreferenceTableTypes (Domain domain)
{
    if (domain == Domain::CableCarrier) {
        return { "Segment" };
    }
#ifdef ServerMainVers_2900
    return { "Segment", "Elbow", "Branch", "Transition" };
#else
    return { "Segment", "Elbow", "Branch" };
#endif
}

// Calls func with the preference table container of the domain and type, and gives back its result.
template <typename FuncT>
static GS::ObjectState WithPreferenceTableContainer (Domain domain, const GS::UniString& type, const FuncT& func)
{
    const auto callWith = [&] (auto container) -> GS::ObjectState {
        if (container.IsErr ()) {
            return CreateFailedExecutionResult (container.UnwrapErr ().kind, "Failed to get the " + type + " preference table container.");
        }
        return func (*container);
    };
    const bool isPiping = domain == Domain::Piping;
    if (domain == Domain::CableCarrier) {
        if (type == "Segment") {
            return callWith (GetCableCarrierSegmentPreferenceTableContainer ());
        }
        return CreateFailedExecutionResult (APIERR_BADPARS, "The CableCarrier domain has only segment preference tables.");
    }
    if (type == "Segment") {
        return isPiping ? callWith (GetPipeSegmentPreferenceTableContainer ()) : callWith (GetDuctSegmentPreferenceTableContainer ());
    }
    if (type == "Elbow") {
        return isPiping ? callWith (GetPipeElbowPreferenceTableContainer ()) : callWith (GetDuctElbowPreferenceTableContainer ());
    }
    if (type == "Branch") {
        return isPiping ? callWith (GetPipeBranchPreferenceTableContainer ()) : callWith (GetDuctBranchPreferenceTableContainer ());
    }
    if (type == "Transition") {
#ifdef ServerMainVers_2900
        return isPiping ? callWith (GetPipeTransitionPreferenceTableContainer ()) : callWith (GetDuctTransitionPreferenceTableContainer ());
#else
        return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "The transition preference tables are available from Archicad 29.");
#endif
    }
    return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid preference table type: " + type);
}

static GS::ObjectState AddPreferenceTable (Domain domain, const GS::UniString& type, const GS::UniString& name)
{
    return WithPreferenceTableContainer (domain, type, [&] (auto& container) -> GS::ObjectState {
        std::optional<ACAPI::Result<ACAPI::MEP::UniqueID>> addResult;
        ACAPI::Result<void> modifyResult = container.Modify ([&] (auto& modifier) {
            addResult.emplace (modifier.AddNewTable (name));
        }, "Add MEP Preference Table");
        if (addResult.has_value () && addResult->IsErr ()) {
            return CreateFailedExecutionResult (addResult->UnwrapErr ().kind, "Failed to add the preference table '" + name + "'." + MEPDomainUnavailableNote ());
        }
        if (modifyResult.IsErr () || !addResult.has_value ()) {
            return CreateFailedExecutionResult (modifyResult.IsErr () ? modifyResult.UnwrapErr ().kind : APIERR_GENERAL, "Failed to add the preference table '" + name + "'." + MEPDomainUnavailableNote ());
        }
        return GS::ObjectState ("guid", (*addResult)->GetGuid ().ToUniString ());
    });
}

static GS::ObjectState DeletePreferenceTable (Domain domain, const GS::UniString& guidStr)
{
    const GS::Guid guid = APIGuid2GSGuid (APIGuidFromString (guidStr.ToCStr ()));
    for (const GS::UniString& type : GetPreferenceTableTypes (domain)) {
        bool found = false;
        GS::ObjectState result = WithPreferenceTableContainer (domain, type, [&] (auto& container) -> GS::ObjectState {
            for (const auto& id : container.GetPreferenceTables ()) {
                if (id.GetGuid () != guid) {
                    continue;
                }
                found = true;
                std::optional<GSErrCode> deleteError;
                ACAPI::Result<void> modifyResult = container.Modify ([&] (auto& modifier) {
                    deleteError = GetErrorOfCall ([&] () { return modifier.Delete (id); });
                }, "Delete MEP Preference Table");
                if (deleteError.has_value () || modifyResult.IsErr ()) {
                    return CreateFailedExecutionResult (deleteError.has_value () ? *deleteError : modifyResult.UnwrapErr ().kind, "Failed to delete the preference table '" + guidStr + "'.");
                }
                return CreateSuccessfulExecutionResult ();
            }
            return CreateSuccessfulExecutionResult ();
        });
        if (found) {
            return result;
        }
    }
    return CreateFailedExecutionResult (APIERR_BADID, "'" + guidStr + "' is not a preference table of the domain.");
}

static GS::Array<Int32> GetReferenceIdsOfSet (const ReferenceSetBase& referenceSet)
{
    GS::Array<Int32> referenceIds;
    for (uint32_t i = 0; i < referenceSet.GetSize (); ++i) {
        auto referenceId = referenceSet.GetReferenceId (i);
        if (referenceId.IsOk ()) {
            referenceIds.Push (static_cast<Int32> (*referenceId));
        }
    }
    return referenceIds;
}

template <typename ReferenceSetResultT>
static GS::ObjectState AddReferenceIds (ReferenceSetResultT referenceSet, const GS::Array<Int32>& referenceIdsToAdd)
{
    if (referenceSet.IsErr ()) {
        return CreateFailedExecutionResult (referenceSet.UnwrapErr ().kind, "Failed to get the reference set.");
    }
    // The ids already in the set are kept: Archicad refuses to add a duplicate.
    const GS::Array<Int32> referenceIds = GetReferenceIdsOfSet (*referenceSet);
    GS::Array<Int32> newReferenceIds;
    for (Int32 referenceId : referenceIdsToAdd) {
        if (!referenceIds.Contains (referenceId) && !newReferenceIds.Contains (referenceId)) {
            newReferenceIds.Push (referenceId);
        }
    }
    if (!newReferenceIds.IsEmpty ()) {
        std::optional<GSErrCode> addError;
        // The modifier type is named, as in DeleteReferenceIds.
        ACAPI::Result<void> modifyResult = referenceSet->Modify ([&] (ReferenceSetBase::Modifier& modifier) {
            for (Int32 referenceId : newReferenceIds) {
                if (!addError.has_value ()) {
                    addError = GetErrorOfCall ([&] () { return modifier.Add (static_cast<uint32_t> (referenceId)); });
                }
            }
        }, "Modify MEP Reference Set");
        if (addError.has_value () || modifyResult.IsErr ()) {
            return CreateFailedExecutionResult (addError.has_value () ? *addError : modifyResult.UnwrapErr ().kind, "Failed to add the reference ids.");
        }
    }
    const GS::Array<Int32> referenceIdsAfter = GetReferenceIdsOfSet (*referenceSet);
    for (Int32 referenceId : referenceIdsToAdd) {
        if (!referenceIdsAfter.Contains (referenceId)) {
            return CreateFailedExecutionResult (APIERR_GENERAL, "The reference id " + GS::ValueToUniString (referenceId) + " is not in the reference set after adding it.");
        }
    }
    return CreateSuccessfulExecutionResult ();
}

template <typename ReferenceSetResultT>
static GS::ObjectState DeleteReferenceIds (ReferenceSetResultT referenceSet, const GS::Array<Int32>& referenceIdsToDelete)
{
    if (referenceSet.IsErr ()) {
        return CreateFailedExecutionResult (referenceSet.UnwrapErr ().kind, "Failed to get the reference set.");
    }
    const GS::Array<Int32> referenceIds = GetReferenceIdsOfSet (*referenceSet);
    for (Int32 referenceId : referenceIdsToDelete) {
        if (!referenceIds.Contains (referenceId)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The reference id " + GS::ValueToUniString (referenceId) + " is not in the reference set.");
        }
    }
    std::optional<GSErrCode> deleteError;
    // The modifier type is named, a generic lambda here crashes MSVC 14.44 (C1001).
    ACAPI::Result<void> modifyResult = referenceSet->Modify ([&] (ReferenceSetBase::Modifier& modifier) {
        for (Int32 referenceId : referenceIdsToDelete) {
            if (!deleteError.has_value ()) {
                deleteError = GetErrorOfCall ([&] () { return modifier.Delete (static_cast<uint32_t> (referenceId)); });
            }
        }
    }, "Modify MEP Reference Set");
    if (deleteError.has_value () || modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (deleteError.has_value () ? *deleteError : modifyResult.UnwrapErr ().kind, "Failed to delete the reference ids.");
    }
    return CreateSuccessfulExecutionResult ();
}

#ifdef ServerMainVers_2900
template <typename AngleSetResultT>
static GS::ObjectState AddAngles (AngleSetResultT angleSet, const GS::Array<double>& anglesToAdd)
{
    if (angleSet.IsErr ()) {
        return CreateFailedExecutionResult (angleSet.UnwrapErr ().kind, "Failed to get the angle set.");
    }
    for (double angleToAdd : anglesToAdd) {
        if (angleToAdd < 1.0 || angleToAdd > 90.0) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The angle " + GS::ValueToUniString (angleToAdd) + " is not between 1 and 90 degrees.");
        }
        for (uint32_t i = 0; i < angleSet->GetSize (); ++i) {
            auto angle = angleSet->GetAngle (i);
            if (angle.IsOk () && std::abs (*angle - angleToAdd) < 1e-9) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "The angle " + GS::ValueToUniString (angleToAdd) + " is already in the angle set.");
            }
        }
    }
    std::optional<GSErrCode> addError;
    // The modifier is the base class's, as in DeleteAngles.
    ACAPI::Result<void> modifyResult = angleSet->Modify ([&] (AngleSetBase::Modifier& modifier) {
        for (double angle : anglesToAdd) {
            if (!addError.has_value ()) {
                addError = GetErrorOfCall ([&] () { return modifier.Add (angle); });
            }
        }
    }, "Modify MEP Angle Set");
    if (addError.has_value () || modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (addError.has_value () ? *addError : modifyResult.UnwrapErr ().kind, "Failed to add the angles.");
    }
    return CreateSuccessfulExecutionResult ();
}

template <typename AngleSetResultT>
static GS::ObjectState DeleteAngles (AngleSetResultT angleSet, const GS::Array<double>& anglesToDelete)
{
    if (angleSet.IsErr ()) {
        return CreateFailedExecutionResult (angleSet.UnwrapErr ().kind, "Failed to get the angle set.");
    }
    // The angles are deleted with the exact value of the set, so a value rounded by JSON still matches.
    std::vector<double> angles;
    for (double angleToDelete : anglesToDelete) {
        std::optional<double> found;
        for (uint32_t i = 0; i < angleSet->GetSize () && !found.has_value (); ++i) {
            auto angle = angleSet->GetAngle (i);
            if (angle.IsOk () && std::abs (*angle - angleToDelete) < 1e-9) {
                found = *angle;
            }
        }
        if (!found.has_value ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The angle " + GS::ValueToUniString (angleToDelete) + " is not in the angle set.");
        }
        angles.push_back (*found);
    }
    std::optional<GSErrCode> deleteError;
    // Like the reference set, the modifier is the base class's: PipeAngleSet::Modifier and DuctAngleSet::Modifier are incomplete types.
    ACAPI::Result<void> modifyResult = angleSet->Modify ([&] (AngleSetBase::Modifier& modifier) {
        for (double angle : angles) {
            if (!deleteError.has_value ()) {
                deleteError = GetErrorOfCall ([&] () { return modifier.Delete (angle); });
            }
        }
    }, "Modify MEP Angle Set");
    if (deleteError.has_value () || modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (deleteError.has_value () ? *deleteError : modifyResult.UnwrapErr ().kind, "Failed to delete the angles.");
    }
    return CreateSuccessfulExecutionResult ();
}
#endif

GS::ObjectState ModifyMEPPreferenceTablesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString domainStr;
    parameters.Get ("domain", domainStr);
    const std::optional<Domain> domain = DomainFromString (domainStr);
    if (!domain.has_value ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid MEP domain: " + domainStr);
    }

    GS::Array<GS::ObjectState> tablesToAdd;
    parameters.Get ("tablesToAdd", tablesToAdd);
    GS::Array<GS::ObjectState> tablesData;
    parameters.Get ("tables", tablesData);
    GS::Array<GS::UniString> tablesToDelete;
    parameters.Get ("tablesToDelete", tablesToDelete);
    GS::Array<Int32> referenceIdsToDelete;
    const bool hasReferenceIdsToDelete = parameters.Get ("referenceIdsToDelete", referenceIdsToDelete);
    GS::Array<Int32> referenceIdsToAdd;
    const bool hasReferenceIdsToAdd = parameters.Get ("referenceIdsToAdd", referenceIdsToAdd);
    GS::Array<double> anglesToAdd;
    const bool hasAnglesToAdd = GetDoubleList (parameters, "anglesToAdd", anglesToAdd);
    GS::Array<double> anglesToDelete;
    const bool hasAnglesToDelete = GetDoubleList (parameters, "anglesToDelete", anglesToDelete);
    if (*domain == Domain::CableCarrier && (hasReferenceIdsToAdd || hasReferenceIdsToDelete || hasAnglesToAdd || hasAnglesToDelete)) {
        return CreateErrorResponse (APIERR_BADPARS, "The CableCarrier domain has no reference set or angle set.");
    }
#ifndef ServerMainVers_2900
    if (hasAnglesToAdd || hasAnglesToDelete) {
        return CreateErrorResponse (APIERR_NOTSUPPORTED, "The angle set is available from Archicad 29.");
    }
#endif

    GS::ObjectState response;
    if (hasReferenceIdsToAdd) {
        response.Add ("addedReferenceIds", *domain == Domain::Piping
            ? AddReferenceIds (GetPipeReferenceSet (), referenceIdsToAdd)
            : AddReferenceIds (GetDuctReferenceSet (), referenceIdsToAdd));
    }
#ifdef ServerMainVers_2900
    if (hasAnglesToAdd) {
        response.Add ("addedAngles", *domain == Domain::Piping
            ? AddAngles (GetPipeAngleSet (), anglesToAdd)
            : AddAngles (GetDuctAngleSet (), anglesToAdd));
    }
#endif

    const auto& addedTables = response.AddList<GS::ObjectState> ("addedTables");
    for (const GS::ObjectState& tableToAdd : tablesToAdd) {
        GS::UniString type;
        GS::UniString name;
        tableToAdd.Get ("type", type);
        tableToAdd.Get ("name", name);
        addedTables (AddPreferenceTable (*domain, type, name));
    }

    const auto& tables = response.AddList<GS::ObjectState> ("tables");
    for (const GS::ObjectState& tableData : tablesData) {
        tables (ModifyPreferenceTableOfDomain (*domain, tableData));
    }

    const auto& deletedTables = response.AddList<GS::ObjectState> ("deletedTables");
    for (const GS::UniString& guidStr : tablesToDelete) {
        deletedTables (DeletePreferenceTable (*domain, guidStr));
    }

    if (hasReferenceIdsToDelete) {
        response.Add ("referenceSet", *domain == Domain::Piping
            ? DeleteReferenceIds (GetPipeReferenceSet (), referenceIdsToDelete)
            : DeleteReferenceIds (GetDuctReferenceSet (), referenceIdsToDelete));
    }
#ifdef ServerMainVers_2900
    if (hasAnglesToDelete) {
        response.Add ("angleSet", *domain == Domain::Piping
            ? DeleteAngles (GetPipeAngleSet (), anglesToDelete)
            : DeleteAngles (GetDuctAngleSet (), anglesToDelete));
    }
#endif

    return response;
}
#else
GS::ObjectState ModifyMEPPreferenceTablesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
}
#endif

#ifdef ServerMainVers_3000

static GS::ObjectState CreateMEPElementIdObjectState (const ACAPI::MEP::UniqueID& id)
{
    return CreateElementIdObjectState (MEPUniqueIDToAPIGuid (id));
}

static void AddElectricalPlacement (GS::ObjectState& os, const ACAPI::MEP::ElementBase& element)
{
    os.Add ("anchorPoint", Create3DCoordinateObjectState (element.GetAnchorPoint ()));
    os.Add ("orientation", CreateMEPOrientationObjectState (element.GetOrientation ()));
    os.Add ("rotation", element.GetBaseRotation ());
    os.Add ("isReflected", element.GetReflected ());
    os.Add ("libraryPartId", CreateGuidObjectState (element.GetObjectId ()));
    os.Add ("xSize", element.GetObjectXSize ());
    os.Add ("ySize", element.GetObjectYSize ());
}

static GS::ObjectState CreateElectricalLoadsObjectState (double total, double phaseA, double phaseB, double phaseC)
{
    GS::ObjectState loadsOs;
    loadsOs.Add ("total", total);
    loadsOs.Add ("phaseA", phaseA);
    loadsOs.Add ("phaseB", phaseB);
    loadsOs.Add ("phaseC", phaseC);
    return loadsOs;
}

// Electrical elements are not listed by GetElemList (API_ExternalElemID), they have to be asked for by their classID.
static GS::Array<API_Guid> CollectElementsOfClass (const API_Guid& classId)
{
    GS::Array<API_Guid> elemList;
    ACAPI_Element_GetElemList (API_ElemType (classId), &elemList);
    return elemList;
}

// The guids of the given elements parameter, or every element accepted by isType when it is not given.
static GS::Array<API_Guid> GetRequestedOrAllElements (const GS::ObjectState& parameters, const char* parameterName, const API_Guid& classId)
{
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get (parameterName, elements)) {
        return CollectElementsOfClass (classId);
    }
    GS::Array<API_Guid> result;
    for (const GS::ObjectState& element : elements) {
        result.Push (GetGuidFromElementsArrayItem (element));
    }
    return result;
}

static GS::ObjectState GetElectricalCircuitDetails (const ACAPI::MEP::UniqueID& circuitId)
{
    ACAPI::Result<ElectricalCircuit> circuit = ElectricalCircuit::Get (circuitId);
    if (circuit.IsErr ()) {
        return CreateErrorResponse (circuit.UnwrapErr ().kind, "Failed to get the electrical circuit.");
    }

    GS::ObjectState circuitOs;
    circuitOs.Add ("elementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (circuitId)));
    circuitOs.Add ("name", circuit->GetCircuitNameWithPrefix ());
    circuitOs.Add ("description", circuit->GetCircuitDescription ());
    circuitOs.Add ("ownerPanelId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (circuit->GetOwnerPanelId ())));

    const auto& childDevices = circuitOs.AddList<GS::ObjectState> ("childDevices");
    for (const ACAPI::MEP::UniqueID& deviceId : circuit->GetChildDeviceIds ()) {
        childDevices (CreateMEPElementIdObjectState (deviceId));
    }
    const auto& childPanels = circuitOs.AddList<GS::ObjectState> ("childPanels");
    for (const ACAPI::MEP::UniqueID& panelId : circuit->GetChildPanelIds ()) {
        childPanels (CreateMEPElementIdObjectState (panelId));
    }

    circuitOs.Add ("voltage", circuit->GetVoltage ());
    circuitOs.Add ("phases", circuit->GetPhaseString ());
    circuitOs.Add ("isPhaseAUsed", circuit->IsPhaseAUsed ());
    circuitOs.Add ("isPhaseBUsed", circuit->IsPhaseBUsed ());
    circuitOs.Add ("isPhaseCUsed", circuit->IsPhaseCUsed ());
    circuitOs.Add ("wiringTypeName", circuit->GetWiringTypeName ());
    circuitOs.Add ("connectedLoad", CreateElectricalLoadsObjectState (circuit->GetConnectedLoad (),
        circuit->GetConnectedLoadPhaseA (), circuit->GetConnectedLoadPhaseB (), circuit->GetConnectedLoadPhaseC ()));
    circuitOs.Add ("demandLoad", CreateElectricalLoadsObjectState (circuit->GetDemandLoad (),
        circuit->GetDemandLoadPhaseA (), circuit->GetDemandLoadPhaseB (), circuit->GetDemandLoadPhaseC ()));
    circuitOs.Add ("voltageDrop", circuit->GetVoltageDrop ());
    circuitOs.Add ("estimatedCableLength", circuit->GetEstimatedCableLength ());
    return circuitOs;
}

#else

// Only the pre-Archicad 30 branches use it; on Archicad 30 it would be an unused variable.
static const char* ElectricalRequiresArchicad30 = "This command requires Archicad 30 or newer.";

#endif

// GetElectricalPanels

GetElectricalPanelsCommand::GetElectricalPanelsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElectricalPanelsCommand::GetName () const
{
    return "GetElectricalPanels";
}

GS::Optional<GS::UniString> GetElectricalPanelsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Optional list of electrical panels. Every electrical panel of the project is returned when it is not given."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetElectricalPanelsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalPanels": {
                "type": "array",
                "description": "The electrical panels, in the order of the given elements.",
                "items": {
                    "$ref": "#/ElectricalPanelDetailsOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalPanels"
        ]
    })";
}

GS::ObjectState GetElectricalPanelsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::ObjectState response;
    const auto& electricalPanels = response.AddList<GS::ObjectState> ("electricalPanels");

    for (const API_Guid& elemGuid : GetRequestedOrAllElements (parameters, "elements", ElectricalPanelID)) {
        ACAPI::Result<ElectricalPanel> panel = ElectricalPanel::Get (Adapter::UniqueID (elemGuid));
        if (panel.IsErr ()) {
            electricalPanels (CreateErrorResponse (panel.UnwrapErr ().kind, "Failed to get the electrical panel."));
            continue;
        }

        GS::ObjectState panelOs;
        panelOs.Add ("elementId", CreateGuidObjectState (elemGuid));
        panelOs.Add ("panelName", panel->GetPanelName ());
        panelOs.Add ("circuitNamePrefix", panel->GetCircuitNamePrefix ());
        panelOs.Add ("circuitIdStyle", static_cast<Int32> (panel->GetCircuitIdStyle ()));

        const auto& circuits = panelOs.AddList<GS::ObjectState> ("circuits");
        for (const ACAPI::MEP::UniqueID& circuitId : panel->GetCircuitIds ()) {
            circuits (CreateMEPElementIdObjectState (circuitId));
        }
        const std::optional<ACAPI::MEP::UniqueID> parentCircuitId = panel->GetParentCircuitId ();
        if (parentCircuitId.has_value ()) {
            panelOs.Add ("parentCircuitId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (*parentCircuitId)));
        }

        AddElectricalPlacement (panelOs, *panel);
        panelOs.Add ("connectedLoad", CreateElectricalLoadsObjectState (panel->GetConnectedLoad (),
            panel->GetConnectedLoadPhaseA (), panel->GetConnectedLoadPhaseB (), panel->GetConnectedLoadPhaseC ()));
        panelOs.Add ("demandLoad", CreateElectricalLoadsObjectState (panel->GetDemandLoad (),
            panel->GetDemandLoadPhaseA (), panel->GetDemandLoadPhaseB (), panel->GetDemandLoadPhaseC ()));
        electricalPanels (panelOs);
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

// GetElectricalCircuits

GetElectricalCircuitsCommand::GetElectricalCircuitsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElectricalCircuitsCommand::GetName () const
{
    return "GetElectricalCircuits";
}

GS::Optional<GS::UniString> GetElectricalCircuitsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Optional list of electrical circuits."
            },
            "electricalPanels": {
                "$ref": "#/Elements",
                "description": "Optional list of electrical panels whose circuits are returned. When neither elements nor electricalPanels is given, every circuit of every electrical panel of the project is returned."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetElectricalCircuitsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalCircuits": {
                "type": "array",
                "description": "The given circuits first, in their order, then the circuits of the given panels, in the order of the panels.",
                "items": {
                    "$ref": "#/ElectricalCircuitDetailsOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalCircuits"
        ]
    })";
}

GS::ObjectState GetElectricalCircuitsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> elements;
    const bool hasElements = parameters.Get ("elements", elements);
    GS::Array<GS::ObjectState> panels;
    const bool hasPanels = parameters.Get ("electricalPanels", panels);

    GS::Array<API_Guid> panelGuids;
    if (hasPanels) {
        for (const GS::ObjectState& panel : panels) {
            panelGuids.Push (GetGuidFromElementsArrayItem (panel));
        }
    } else if (!hasElements) {
        panelGuids = CollectElementsOfClass (ElectricalPanelID);
    }

    GS::ObjectState response;
    const auto& electricalCircuits = response.AddList<GS::ObjectState> ("electricalCircuits");

    for (const GS::ObjectState& element : elements) {
        electricalCircuits (GetElectricalCircuitDetails (Adapter::UniqueID (GetGuidFromElementsArrayItem (element))));
    }
    for (const API_Guid& panelGuid : panelGuids) {
        ACAPI::Result<ElectricalPanel> panel = ElectricalPanel::Get (Adapter::UniqueID (panelGuid));
        if (panel.IsErr ()) {
            electricalCircuits (CreateErrorResponse (panel.UnwrapErr ().kind, "Failed to get the electrical panel."));
            continue;
        }
        for (const ACAPI::MEP::UniqueID& circuitId : panel->GetCircuitIds ()) {
            electricalCircuits (GetElectricalCircuitDetails (circuitId));
        }
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

// GetElectricalDevices

GetElectricalDevicesCommand::GetElectricalDevicesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElectricalDevicesCommand::GetName () const
{
    return "GetElectricalDevices";
}

GS::Optional<GS::UniString> GetElectricalDevicesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Optional list of electrical devices. Every electrical device of the project is returned when it is not given."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetElectricalDevicesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalDevices": {
                "type": "array",
                "description": "The electrical devices, in the order of the given elements.",
                "items": {
                    "$ref": "#/ElectricalDeviceDetailsOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalDevices"
        ]
    })";
}

GS::ObjectState GetElectricalDevicesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::ObjectState response;
    const auto& electricalDevices = response.AddList<GS::ObjectState> ("electricalDevices");

    for (const API_Guid& elemGuid : GetRequestedOrAllElements (parameters, "elements", ElectricalDeviceID)) {
        ACAPI::Result<ElectricalDevice> device = ElectricalDevice::Get (Adapter::UniqueID (elemGuid));
        if (device.IsErr ()) {
            electricalDevices (CreateErrorResponse (device.UnwrapErr ().kind, "Failed to get the electrical device."));
            continue;
        }

        GS::ObjectState deviceOs;
        deviceOs.Add ("elementId", CreateGuidObjectState (elemGuid));
        const std::optional<ACAPI::MEP::UniqueID> parentCircuitId = device->GetParentCircuitId ();
        if (parentCircuitId.has_value ()) {
            deviceOs.Add ("parentCircuitId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (*parentCircuitId)));
        }
        AddElectricalPlacement (deviceOs, *device);
        deviceOs.Add ("apparentPower", static_cast<double> (device->GetApparentPower ()));
        deviceOs.Add ("isApparentPowerEnabled", device->GetApparentPowerEnabled ());
        deviceOs.Add ("loadClassificationName", device->GetLoadClassificationName ());
        deviceOs.Add ("demandLoad", device->GetDemandLoad ());

        const auto& connectedElements = deviceOs.AddList<GS::ObjectState> ("connectedElements");
        for (const ACAPI::MEP::UniqueID& connectedId : device->GetDirectConnectedMEPElementIds ()) {
            connectedElements (CreateMEPElementIdObjectState (connectedId));
        }
        electricalDevices (deviceOs);
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

// GetElectricalProjectSettings

GetElectricalProjectSettingsCommand::GetElectricalProjectSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElectricalProjectSettingsCommand::GetName () const
{
    return "GetElectricalProjectSettings";
}

GS::Optional<GS::UniString> GetElectricalProjectSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "voltage": {
                "type": "number",
                "description": "The default voltage of the project."
            },
            "wiringTypes": {
                "type": "array",
                "items": {
                    "$ref": "#/ElectricalWiringType"
                }
            },
            "loadClassifications": {
                "type": "array",
                "items": {
                    "$ref": "#/ElectricalLoadClassification"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "voltage",
            "wiringTypes",
            "loadClassifications"
        ]
    })";
}

GS::ObjectState GetElectricalProjectSettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    ACAPI::Result<ElectricalProjectSettings> settings = GetElectricalProjectSettings (ACAPI_GetToken ());
    if (settings.IsErr ()) {
        return CreateErrorResponse (settings.UnwrapErr ().kind, "Failed to get the electrical project settings.");
    }

    GS::ObjectState response;
    response.Add ("voltage", settings->GetVoltage ());

    const auto& wiringTypes = response.AddList<GS::ObjectState> ("wiringTypes");
    for (const GS::UniString& name : settings->GetWiringTypeNames ()) {
        wiringTypes (GS::ObjectState ("name", name, "crossSectionalArea", settings->GetWiringTypeCrossSectionalArea (name)));
    }
    const auto& loadClassifications = response.AddList<GS::ObjectState> ("loadClassifications");
    for (const GS::UniString& name : settings->GetLoadClassificationNames ()) {
        loadClassifications (GS::ObjectState ("name", name, "demandFactor", settings->GetLoadClassificationDemandFactor (name)));
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

#ifdef ServerMainVers_3000

static Orientation GetMEPOrientationFromObjectState (const GS::ObjectState& orientationOs)
{
    Orientation orientation = { { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 } };
    const GS::ObjectState* direction = orientationOs.Get ("direction");
    if (direction != nullptr) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (*direction);
        orientation.direction = { coord.x, coord.y, coord.z };
    }
    const GS::ObjectState* rotation = orientationOs.Get ("rotation");
    if (rotation != nullptr) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (*rotation);
        orientation.rotation = { coord.x, coord.y, coord.z };
    }
    return orientation;
}

// Applies the optional library part, size, rotation and mirroring of the given data to an electrical default before placing it.
template <typename DefaultT>
static ACAPI::Result<void> ApplyElectricalDefaultPlacement (DefaultT& elemDefault, const GS::ObjectState& data)
{
    return elemDefault.Modify ([&](ACAPI::MEP::ElementDefault::Modifier& modifier) -> ACAPI::Result<void> {
        // The library part first, the sizes are meant for the new library part.
        const GS::ObjectState* libraryPartId = data.Get ("libraryPartId");
        if (libraryPartId != nullptr) {
            modifier.SetObjectId (GetGuidFromObjectState (*libraryPartId));
        }
        double size = 0.0;
        if (data.Get ("xSize", size)) {
            ACAPI::Result<void> result = modifier.SetObjectXSize (size);
            if (result.IsErr ()) {
                return result;
            }
        }
        if (data.Get ("ySize", size)) {
            ACAPI::Result<void> result = modifier.SetObjectYSize (size);
            if (result.IsErr ()) {
                return result;
            }
        }
        double rotation = 0.0;
        if (data.Get ("rotation", rotation)) {
            modifier.SetBaseRotation (rotation);
        }
        bool isReflected = false;
        if (data.Get ("isReflected", isReflected)) {
            modifier.SetReflected (isReflected);
        }
        return ACAPI::Ok ();
    });
}

// Applies the optional placement fields of the given data to an electrical panel or device. Returns false if any of them failed.
static bool ApplyElectricalPlacement (ModifiableElementBase::Modifier& modifier, const GS::ObjectState& data)
{
    bool success = true;
    const GS::ObjectState* libraryPartId = data.Get ("libraryPartId");
    if (libraryPartId != nullptr) {
        modifier.SetObjectId (GetGuidFromObjectState (*libraryPartId));
    }
    const GS::ObjectState* anchorPoint = data.Get ("anchorPoint");
    if (anchorPoint != nullptr) {
        modifier.SetAnchorPoint (Get3DCoordinateFromObjectState (*anchorPoint));
    }
    const GS::ObjectState* orientation = data.Get ("orientation");
    if (orientation != nullptr) {
        modifier.SetOrientation (GetMEPOrientationFromObjectState (*orientation));
    }
    double rotation = 0.0;
    if (data.Get ("rotation", rotation)) {
        modifier.SetBaseRotation (rotation);
    }
    bool isReflected = false;
    if (data.Get ("isReflected", isReflected)) {
        modifier.SetReflected (isReflected);
    }
    double size = 0.0;
    if (data.Get ("xSize", size)) {
        success &= modifier.SetObjectXSize (size).IsOk ();
    }
    if (data.Get ("ySize", size)) {
        success &= modifier.SetObjectYSize (size).IsOk ();
    }
    return success;
}

// Archicad keeps the old library part when the given one does not exist, so the result has to be checked.
static bool IsRequestedLibraryPartUsed (const API_Guid& usedLibraryPartId, const GS::ObjectState& data)
{
    const GS::ObjectState* libraryPartId = data.Get ("libraryPartId");
    return libraryPartId == nullptr || usedLibraryPartId == GetGuidFromObjectState (*libraryPartId);
}

static const char* LibraryPartNotFound = "The library part given in 'libraryPartId' was not found.";

// Some library parts (for example the electrical outlet) calculate their own size and ignore the given one without an error.
static bool IsRequestedSizeUsed (double xSize, double ySize, const GS::ObjectState& data)
{
    const double tolerance = 1e-4;
    double size = 0.0;
    if (data.Get ("xSize", size) && std::fabs (xSize - size) > tolerance) {
        return false;
    }
    if (data.Get ("ySize", size) && std::fabs (ySize - size) > tolerance) {
        return false;
    }
    return true;
}

static const char* SizeNotApplied = "The library part does not allow the given 'xSize' or 'ySize', it keeps its own size.";

static bool HasAnyField (const GS::ObjectState& data, std::initializer_list<const char*> fieldNames)
{
    for (const char* fieldName : fieldNames) {
        if (data.Contains (fieldName)) {
            return true;
        }
    }
    return false;
}

static bool ContainsName (const std::vector<GS::UniString>& names, const GS::UniString& name)
{
    return std::find (names.begin (), names.end (), name) != names.end ();
}

// An empty load classification name means "Not set".
static bool IsKnownLoadClassification (const GS::UniString& name)
{
    if (name.IsEmpty ()) {
        return true;
    }
    ACAPI::Result<ElectricalProjectSettings> settings = GetElectricalProjectSettings (ACAPI_GetToken ());
    return settings.IsOk () && ContainsName (settings->GetLoadClassificationNames (), name);
}

// An empty wiring type name means "Not set".
static bool IsKnownWiringType (const GS::UniString& name)
{
    if (name.IsEmpty ()) {
        return true;
    }
    ACAPI::Result<ElectricalProjectSettings> settings = GetElectricalProjectSettings (ACAPI_GetToken ());
    return settings.IsOk () && ContainsName (settings->GetWiringTypeNames (), name);
}

// Modifies the electrical panels or devices listed in the given parameter, each in its own undo step: sets the fields of its type
// with setFields and the placement fields, then checks that Archicad used the given library part and size.
// validate returns an error message for an item that must not be modified.
template <typename ElementT, typename ValidateFunc, typename SetFieldsFunc>
static GS::ObjectState ModifyElectricalElements (const GS::ObjectState& parameters,
                                                 const char* dataListName,
                                                 const char* elementName,
                                                 const GS::UniString& undoString,
                                                 const ValidateFunc& validate,
                                                 const SetFieldsFunc& setFields)
{
    GS::Array<GS::ObjectState> elementsData;
    if (!parameters.Get (dataListName, elementsData)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("Invalid or missing '") + dataListName + "' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // The modified elements are reported to the notification clients as changed (#1825), also
    // when only the library part or the size was not applied: the other changes were made.
    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (elementsData);

    for (const GS::ObjectState& elementData : elementsData) {
        const GS::ObjectState* elementId = elementData.Get ("elementId");
        if (elementId == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'elementId' parameter."));
            continue;
        }

        const std::optional<GS::UniString> validationError = validate (elementData);
        if (validationError.has_value ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, validationError.value ()));
            continue;
        }

        ACAPI::Result<ElementT> element = ElementT::Get (Adapter::UniqueID (GetGuidFromObjectState (*elementId)));
        if (element.IsErr ()) {
            executionResults (CreateFailedExecutionResult (element.UnwrapErr ().kind, GS::UniString ("Failed to get the ") + elementName + "."));
            continue;
        }

        bool placementSuccess = true;
        ACAPI::Result<void> modifyResult = element->Modify ([&](typename ElementT::Modifier& modifier) {
            setFields (modifier, elementData);
            placementSuccess = ApplyElectricalPlacement (modifier, elementData);
        }, undoString);

        if (modifyResult.IsErr ()) {
            executionResults (CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, GS::UniString ("Failed to modify the ") + elementName + "."));
        } else if (!placementSuccess) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString ("Failed to set the size of the ") + elementName + "."));
        } else {
            changeReporter.MarkChanged (GetGuidFromObjectState (*elementId));
            ACAPI::Result<ElementT> modified = ElementT::Get (Adapter::UniqueID (GetGuidFromObjectState (*elementId)));
            if (modified.IsOk () && !IsRequestedLibraryPartUsed (modified->GetObjectId (), elementData)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, GS::UniString (LibraryPartNotFound) + " The other changes were made."));
            } else if (modified.IsOk () && !IsRequestedSizeUsed (modified->GetObjectXSize (), modified->GetObjectYSize (), elementData)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString (SizeNotApplied) + " The other changes were made."));
            } else {
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }
    }

    changeReporter.Report ();

    return response;
}

#endif

CreateElectricalPanelsCommand::CreateElectricalPanelsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateElectricalPanelsCommand::GetName () const
{
    return "CreateElectricalPanels";
}

GS::Optional<GS::UniString> CreateElectricalPanelsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalPanelsData": {
                "type": "array",
                "description": "Array of data to create electrical panels. The fields that are not given are taken from the default settings of the Electrical Panel tool.",
                "items": {
                    "$ref": "#/ElectricalPanelData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalPanelsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateElectricalPanelsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateElectricalPanelsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> electricalPanelsData;
    if (!parameters.Get ("electricalPanelsData", electricalPanelsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'electricalPanelsData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    // Created in the model whatever window is in front (ModelDatabaseScope).
    const ModelDatabaseScope modelDatabase;
    if (modelDatabase.GetError () != NoError) {
        return CreateErrorResponse (modelDatabase.GetError (), "Failed to make the floor plan the current database, which is needed to create an electrical panel, so nothing was created.");
    }

    ACAPI_CallUndoableCommand ("Create Electrical Panels", [&]() -> GSErrCode {
        for (const GS::ObjectState& panelData : electricalPanelsData) {
            const GS::ObjectState* position = panelData.Get ("position");
            if (position == nullptr) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Missing 'position' parameter."));
                continue;
            }

            ACAPI::Result<ElectricalPanelDefault> panelDefault = CreateElectricalPanelDefault ();
            if (panelDefault.IsErr ()) {
                elements (CreateErrorResponse (panelDefault.UnwrapErr ().kind, "Failed to get the default electrical panel."));
                continue;
            }
            ACAPI::Result<void> defaultResult = ApplyElectricalDefaultPlacement (*panelDefault, panelData);
            if (defaultResult.IsErr ()) {
                elements (CreateErrorResponse (defaultResult.UnwrapErr ().kind, "Failed to set the library part, size, rotation or mirroring of the electrical panel."));
                continue;
            }
            if (!IsRequestedLibraryPartUsed (panelDefault->GetObjectId (), panelData)) {
                elements (CreateErrorResponse (APIERR_BADID, LibraryPartNotFound));
                continue;
            }

            const GS::ObjectState* orientationOs = panelData.Get ("orientation");
            const Orientation orientation = orientationOs != nullptr ? GetMEPOrientationFromObjectState (*orientationOs) : GetMEPOrientationFromObjectState (GS::ObjectState ());
            ACAPI::Result<ACAPI::MEP::UniqueID> newPanelId = panelDefault->Place (Get3DCoordinateFromObjectState (*position), orientation);
            if (newPanelId.IsErr ()) {
                elements (CreateErrorResponse (newPanelId.UnwrapErr ().kind, "Failed to place the electrical panel." + MEPDomainUnavailableNote ()));
                continue;
            }
            if (HasAnyField (panelData, { "xSize", "ySize" })) {
                ACAPI::Result<ElectricalPanel> placed = ElectricalPanel::Get (newPanelId.Unwrap ());
                if (placed.IsOk () && !IsRequestedSizeUsed (placed->GetObjectXSize (), placed->GetObjectYSize (), panelData)) {
                    ACAPI_Element_Delete ({ MEPUniqueIDToAPIGuid (newPanelId.Unwrap ()) });
                    elements (CreateErrorResponse (APIERR_BADPARS, SizeNotApplied));
                    continue;
                }
            }

            if (HasAnyField (panelData, { "panelName", "circuitNamePrefix", "circuitIdStyle" })) {
                ACAPI::Result<ElectricalPanel> panel = ElectricalPanel::Get (newPanelId.Unwrap ());
                ACAPI::Result<void> modifyResult = panel.IsErr () ? ACAPI::Result<void> (panel.UnwrapErr (), panel.Token ()) : panel->Modify ([&](ElectricalPanel::Modifier& modifier) {
                    GS::UniString text;
                    if (panelData.Get ("panelName", text)) {
                        modifier.SetPanelName (text);
                    }
                    if (panelData.Get ("circuitNamePrefix", text)) {
                        modifier.SetCircuitNamePrefix (text);
                    }
                    Int32 circuitIdStyle = 0;
                    if (panelData.Get ("circuitIdStyle", circuitIdStyle)) {
                        modifier.SetCircuitIdStyle (static_cast<short> (circuitIdStyle));
                    }
                }, "Set Electrical Panel Data");
                if (modifyResult.IsErr ()) {
                    elements (CreateErrorResponse (modifyResult.UnwrapErr ().kind, "The electrical panel was placed, but its name, circuit name prefix or circuit id style could not be set."));
                    continue;
                }
            }

            elements (CreateMEPElementIdObjectState (newPanelId.Unwrap ()));
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

CreateElectricalDevicesCommand::CreateElectricalDevicesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateElectricalDevicesCommand::GetName () const
{
    return "CreateElectricalDevices";
}

GS::Optional<GS::UniString> CreateElectricalDevicesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalDevicesData": {
                "type": "array",
                "description": "Array of data to create electrical devices. The fields that are not given are taken from the default settings of the Electrical Device tool.",
                "items": {
                    "$ref": "#/ElectricalDeviceData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalDevicesData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateElectricalDevicesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateElectricalDevicesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> electricalDevicesData;
    if (!parameters.Get ("electricalDevicesData", electricalDevicesData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'electricalDevicesData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    // Created in the model whatever window is in front (ModelDatabaseScope).
    const ModelDatabaseScope modelDatabase;
    if (modelDatabase.GetError () != NoError) {
        return CreateErrorResponse (modelDatabase.GetError (), "Failed to make the floor plan the current database, which is needed to create an electrical device, so nothing was created.");
    }

    ACAPI_CallUndoableCommand ("Create Electrical Devices", [&]() -> GSErrCode {
        for (const GS::ObjectState& deviceData : electricalDevicesData) {
            const GS::ObjectState* position = deviceData.Get ("position");
            if (position == nullptr) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Missing 'position' parameter."));
                continue;
            }

            GS::UniString loadClassificationName;
            const bool hasLoadClassification = deviceData.Get ("loadClassificationName", loadClassificationName);
            if (hasLoadClassification && !IsKnownLoadClassification (loadClassificationName)) {
                elements (CreateErrorResponse (APIERR_BADPARS, "The load classification '" + loadClassificationName + "' is not defined in the electrical project settings."));
                continue;
            }

            const GS::ObjectState* circuitId = deviceData.Get ("circuitId");
            if (circuitId != nullptr && ElectricalCircuit::Get (Adapter::UniqueID (GetGuidFromObjectState (*circuitId))).IsErr ()) {
                elements (CreateErrorResponse (APIERR_BADID, "The 'circuitId' is not an electrical circuit."));
                continue;
            }

            ACAPI::Result<ElectricalDeviceDefault> deviceDefault = CreateElectricalDeviceDefault ();
            if (deviceDefault.IsErr ()) {
                elements (CreateErrorResponse (deviceDefault.UnwrapErr ().kind, "Failed to get the default electrical device."));
                continue;
            }
            ACAPI::Result<void> defaultResult = ApplyElectricalDefaultPlacement (*deviceDefault, deviceData);
            if (defaultResult.IsErr ()) {
                elements (CreateErrorResponse (defaultResult.UnwrapErr ().kind, "Failed to set the library part, size, rotation or mirroring of the electrical device."));
                continue;
            }
            if (!IsRequestedLibraryPartUsed (deviceDefault->GetObjectId (), deviceData)) {
                elements (CreateErrorResponse (APIERR_BADID, LibraryPartNotFound));
                continue;
            }

            const GS::ObjectState* orientationOs = deviceData.Get ("orientation");
            const Orientation orientation = orientationOs != nullptr ? GetMEPOrientationFromObjectState (*orientationOs) : GetMEPOrientationFromObjectState (GS::ObjectState ());
            ACAPI::Result<ACAPI::MEP::UniqueID> newDeviceId = deviceDefault->Place (Get3DCoordinateFromObjectState (*position), orientation);
            if (newDeviceId.IsErr ()) {
                elements (CreateErrorResponse (newDeviceId.UnwrapErr ().kind, "Failed to place the electrical device." + MEPDomainUnavailableNote ()));
                continue;
            }
            if (HasAnyField (deviceData, { "xSize", "ySize" })) {
                ACAPI::Result<ElectricalDevice> placed = ElectricalDevice::Get (newDeviceId.Unwrap ());
                if (placed.IsOk () && !IsRequestedSizeUsed (placed->GetObjectXSize (), placed->GetObjectYSize (), deviceData)) {
                    ACAPI_Element_Delete ({ MEPUniqueIDToAPIGuid (newDeviceId.Unwrap ()) });
                    elements (CreateErrorResponse (APIERR_BADPARS, SizeNotApplied));
                    continue;
                }
            }

            if (HasAnyField (deviceData, { "apparentPower", "isApparentPowerEnabled", "loadClassificationName", "circuitId" })) {
                ACAPI::Result<ElectricalDevice> device = ElectricalDevice::Get (newDeviceId.Unwrap ());
                ACAPI::Result<void> modifyResult = device.IsErr () ? ACAPI::Result<void> (device.UnwrapErr (), device.Token ()) : device->Modify ([&](ElectricalDevice::Modifier& modifier) {
                    Int32 apparentPower = 0;
                    if (deviceData.Get ("apparentPower", apparentPower)) {
                        modifier.SetApparentPower (static_cast<uint32_t> (apparentPower));
                    }
                    bool isApparentPowerEnabled = false;
                    if (deviceData.Get ("isApparentPowerEnabled", isApparentPowerEnabled)) {
                        modifier.SetApparentPowerEnabled (isApparentPowerEnabled);
                    }
                    if (hasLoadClassification) {
                        modifier.SetLoadClassificationName (loadClassificationName);
                    }
                    if (circuitId != nullptr) {
                        modifier.ConnectToCircuit (Adapter::UniqueID (GetGuidFromObjectState (*circuitId)));
                    }
                }, "Set Electrical Device Data");
                if (modifyResult.IsErr ()) {
                    elements (CreateErrorResponse (modifyResult.UnwrapErr ().kind, "The electrical device was placed, but its electrical data or circuit could not be set."));
                    continue;
                }
            }

            elements (CreateMEPElementIdObjectState (newDeviceId.Unwrap ()));
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

ModifyElectricalPanelsCommand::ModifyElectricalPanelsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyElectricalPanelsCommand::GetName () const
{
    return "ModifyElectricalPanels";
}

GS::Optional<GS::UniString> ModifyElectricalPanelsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalPanelsData": {
                "type": "array",
                "description": "Array of data to modify electrical panels. Only the given fields are changed.",
                "items": {
                    "$ref": "#/ElectricalPanelModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalPanelsData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyElectricalPanelsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyElectricalPanelsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    return ModifyElectricalElements<ElectricalPanel> (parameters, "electricalPanelsData", "electrical panel", "Modify Electrical Panel",
        [](const GS::ObjectState&) -> std::optional<GS::UniString> {
            return std::nullopt;
        },
        [](ElectricalPanel::Modifier& modifier, const GS::ObjectState& panelData) {
            GS::UniString text;
            if (panelData.Get ("panelName", text)) {
                modifier.SetPanelName (text);
            }
            if (panelData.Get ("circuitNamePrefix", text)) {
                modifier.SetCircuitNamePrefix (text);
            }
            Int32 circuitIdStyle = 0;
            if (panelData.Get ("circuitIdStyle", circuitIdStyle)) {
                modifier.SetCircuitIdStyle (static_cast<short> (circuitIdStyle));
            }
        });
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

CreateElectricalCircuitsCommand::CreateElectricalCircuitsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateElectricalCircuitsCommand::GetName () const
{
    return "CreateElectricalCircuits";
}

GS::Optional<GS::UniString> CreateElectricalCircuitsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalCircuitsData": {
                "type": "array",
                "description": "Array of data to create electrical circuits. Each item adds one circuit to the given panel.",
                "items": {
                    "$ref": "#/ElectricalCircuitData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalCircuitsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateElectricalCircuitsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

#ifdef ServerMainVers_3000

// Sets the given circuit fields of the data. Returns the error of the modification, if any.
static std::optional<ACAPI::Error> ModifyElectricalCircuit (ElectricalCircuit& circuit, const GS::ObjectState& circuitData, const GS::UniString& undoString)
{
    ACAPI::Result<void> modifyResult = circuit.Modify ([&](ElectricalCircuit::Modifier& modifier) {
        GS::UniString text;
        if (circuitData.Get ("description", text)) {
            modifier.SetCircuitDescription (text);
        }
        if (circuitData.Get ("wiringTypeName", text)) {
            modifier.SetWiringTypeName (text);
        }
        double voltage = 0.0;
        if (circuitData.Get ("voltage", voltage)) {
            modifier.SetVoltage (voltage);
        }
        bool isUsed = false;
        if (circuitData.Get ("isPhaseAUsed", isUsed)) {
            modifier.SetIsPhaseAUsed (isUsed);
        }
        if (circuitData.Get ("isPhaseBUsed", isUsed)) {
            modifier.SetIsPhaseBUsed (isUsed);
        }
        if (circuitData.Get ("isPhaseCUsed", isUsed)) {
            modifier.SetIsPhaseCUsed (isUsed);
        }
    }, undoString);
    if (modifyResult.IsErr ()) {
        return modifyResult.UnwrapErr ();
    }
    return std::nullopt;
}

#endif

GS::ObjectState CreateElectricalCircuitsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> electricalCircuitsData;
    if (!parameters.Get ("electricalCircuitsData", electricalCircuitsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'electricalCircuitsData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    for (const GS::ObjectState& circuitData : electricalCircuitsData) {
        const GS::ObjectState* panelId = circuitData.Get ("electricalPanelId");
        if (panelId == nullptr) {
            elements (CreateErrorResponse (APIERR_BADPARS, "Missing 'electricalPanelId' parameter."));
            continue;
        }

        GS::UniString wiringTypeName;
        if (circuitData.Get ("wiringTypeName", wiringTypeName) && !IsKnownWiringType (wiringTypeName)) {
            elements (CreateErrorResponse (APIERR_BADPARS, "The wiring type '" + wiringTypeName + "' is not defined in the electrical project settings."));
            continue;
        }

        ACAPI::Result<ElectricalPanel> panel = ElectricalPanel::Get (Adapter::UniqueID (GetGuidFromObjectState (*panelId)));
        if (panel.IsErr ()) {
            elements (CreateErrorResponse (panel.UnwrapErr ().kind, "Failed to get the electrical panel."));
            continue;
        }

        std::optional<ACAPI::MEP::UniqueID> newCircuitId;
        std::optional<ACAPI::Error> addError;
        ACAPI::Result<void> modifyResult = panel->Modify ([&](ElectricalPanel::Modifier& modifier) {
            ACAPI::Result<ACAPI::MEP::UniqueID> result = modifier.AddCircuit ();
            if (result.IsOk ()) {
                newCircuitId = result.Unwrap ();
            } else {
                addError = result.UnwrapErr ();
            }
        }, "Create Electrical Circuit");

        if (addError.has_value () || modifyResult.IsErr () || !newCircuitId.has_value ()) {
            const GSErrCode errorCode = addError.has_value () ? addError->kind : (modifyResult.IsErr () ? modifyResult.UnwrapErr ().kind : APIERR_GENERAL);
            elements (CreateErrorResponse (errorCode, "Failed to add a circuit to the electrical panel."));
            continue;
        }

        if (HasAnyField (circuitData, { "description", "voltage", "wiringTypeName", "isPhaseAUsed", "isPhaseBUsed", "isPhaseCUsed" })) {
            ACAPI::Result<ElectricalCircuit> circuit = ElectricalCircuit::Get (newCircuitId.value ());
            const std::optional<ACAPI::Error> circuitError = circuit.IsErr () ? std::optional<ACAPI::Error> (circuit.UnwrapErr ()) : ModifyElectricalCircuit (*circuit, circuitData, "Set Electrical Circuit Data");
            if (circuitError.has_value ()) {
                elements (CreateErrorResponse (circuitError->kind, "The circuit was added, but its data could not be set."));
                continue;
            }
        }

        elements (CreateMEPElementIdObjectState (newCircuitId.value ()));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

DeleteElectricalCircuitsCommand::DeleteElectricalCircuitsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteElectricalCircuitsCommand::GetName () const
{
    return "DeleteElectricalCircuits";
}

GS::Optional<GS::UniString> DeleteElectricalCircuitsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalCircuits": {
                "$ref": "#/Elements",
                "description": "The circuits to remove from their panels."
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalCircuits"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteElectricalCircuitsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeleteElectricalCircuitsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> electricalCircuits;
    if (!parameters.Get ("electricalCircuits", electricalCircuits)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'electricalCircuits' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& circuitItem : electricalCircuits) {
        const ACAPI::MEP::UniqueID circuitId = Adapter::UniqueID (GetGuidFromElementsArrayItem (circuitItem));
        ACAPI::Result<ElectricalCircuit> circuit = ElectricalCircuit::Get (circuitId);
        if (circuit.IsErr ()) {
            executionResults (CreateFailedExecutionResult (circuit.UnwrapErr ().kind, "Failed to get the electrical circuit."));
            continue;
        }

        ACAPI::Result<ElectricalPanel> panel = ElectricalPanel::Get (circuit->GetOwnerPanelId ());
        if (panel.IsErr ()) {
            executionResults (CreateFailedExecutionResult (panel.UnwrapErr ().kind, "Failed to get the panel of the electrical circuit."));
            continue;
        }

        std::optional<ACAPI::Error> removeError;
        ACAPI::Result<void> modifyResult = panel->Modify ([&](ElectricalPanel::Modifier& modifier) {
            ACAPI::Result<void> result = modifier.RemoveCircuit (circuitId);
            if (result.IsErr ()) {
                removeError = result.UnwrapErr ();
            }
        }, "Delete Electrical Circuit");

        if (removeError.has_value ()) {
            executionResults (CreateFailedExecutionResult (removeError->kind, "Failed to remove the circuit from its panel."));
        } else if (modifyResult.IsErr ()) {
            executionResults (CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, "Failed to remove the circuit from its panel."));
        } else {
            executionResults (CreateSuccessfulExecutionResult ());
        }
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

ModifyElectricalCircuitsCommand::ModifyElectricalCircuitsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyElectricalCircuitsCommand::GetName () const
{
    return "ModifyElectricalCircuits";
}

GS::Optional<GS::UniString> ModifyElectricalCircuitsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalCircuitsData": {
                "type": "array",
                "description": "Array of data to modify electrical circuits. Only the given fields are changed.",
                "items": {
                    "$ref": "#/ElectricalCircuitModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalCircuitsData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyElectricalCircuitsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyElectricalCircuitsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> electricalCircuitsData;
    if (!parameters.Get ("electricalCircuitsData", electricalCircuitsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'electricalCircuitsData' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& circuitData : electricalCircuitsData) {
        const GS::ObjectState* elementId = circuitData.Get ("elementId");
        if (elementId == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'elementId' parameter."));
            continue;
        }

        GS::UniString wiringTypeName;
        if (circuitData.Get ("wiringTypeName", wiringTypeName) && !IsKnownWiringType (wiringTypeName)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The wiring type '" + wiringTypeName + "' is not defined in the electrical project settings."));
            continue;
        }

        ACAPI::Result<ElectricalCircuit> circuit = ElectricalCircuit::Get (Adapter::UniqueID (GetGuidFromObjectState (*elementId)));
        if (circuit.IsErr ()) {
            executionResults (CreateFailedExecutionResult (circuit.UnwrapErr ().kind, "Failed to get the electrical circuit."));
            continue;
        }

        const std::optional<ACAPI::Error> error = ModifyElectricalCircuit (*circuit, circuitData, "Modify Electrical Circuit");
        executionResults (error.has_value ()
            ? CreateFailedExecutionResult (error->kind, "Failed to modify the electrical circuit.")
            : CreateSuccessfulExecutionResult ());
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

ModifyElectricalDevicesCommand::ModifyElectricalDevicesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyElectricalDevicesCommand::GetName () const
{
    return "ModifyElectricalDevices";
}

GS::Optional<GS::UniString> ModifyElectricalDevicesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "electricalDevicesData": {
                "type": "array",
                "description": "Array of data to modify electrical devices. Only the given fields are changed.",
                "items": {
                    "$ref": "#/ElectricalDeviceModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "electricalDevicesData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyElectricalDevicesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyElectricalDevicesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    return ModifyElectricalElements<ElectricalDevice> (parameters, "electricalDevicesData", "electrical device", "Modify Electrical Device",
        [](const GS::ObjectState& deviceData) -> std::optional<GS::UniString> {
            GS::UniString loadClassificationName;
            if (deviceData.Get ("loadClassificationName", loadClassificationName) && !IsKnownLoadClassification (loadClassificationName)) {
                return "The load classification '" + loadClassificationName + "' is not defined in the electrical project settings.";
            }
            return std::nullopt;
        },
        [](ElectricalDevice::Modifier& modifier, const GS::ObjectState& deviceData) {
            Int32 apparentPower = 0;
            if (deviceData.Get ("apparentPower", apparentPower)) {
                modifier.SetApparentPower (static_cast<uint32_t> (apparentPower));
            }
            bool isApparentPowerEnabled = false;
            if (deviceData.Get ("isApparentPowerEnabled", isApparentPowerEnabled)) {
                modifier.SetApparentPowerEnabled (isApparentPowerEnabled);
            }
            GS::UniString loadClassificationName;
            if (deviceData.Get ("loadClassificationName", loadClassificationName)) {
                modifier.SetLoadClassificationName (loadClassificationName);
            }
        });
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

ConnectToElectricalCircuitsCommand::ConnectToElectricalCircuitsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ConnectToElectricalCircuitsCommand::GetName () const
{
    return "ConnectToElectricalCircuits";
}

GS::Optional<GS::UniString> ConnectToElectricalCircuitsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "connectionsData": {
                "type": "array",
                "description": "Array of electrical devices or panels and the circuits to connect them to. A panel connected to a circuit becomes a sub-panel of the panel of that circuit.",
                "items": {
                    "$ref": "#/ElectricalCircuitConnectionData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "connectionsData"
        ]
    })";
}

GS::Optional<GS::UniString> ConnectToElectricalCircuitsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ConnectToElectricalCircuitsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> connectionsData;
    if (!parameters.Get ("connectionsData", connectionsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'connectionsData' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // The connected devices and panels are reported to the notification clients as changed (#1825).
    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (connectionsData);

    for (const GS::ObjectState& connectionData : connectionsData) {
        const GS::ObjectState* elementId = connectionData.Get ("elementId");
        const GS::ObjectState* circuitIdOs = connectionData.Get ("circuitId");
        if (elementId == nullptr || circuitIdOs == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'elementId' or 'circuitId' parameter."));
            continue;
        }

        const ACAPI::MEP::UniqueID circuitId = Adapter::UniqueID (GetGuidFromObjectState (*circuitIdOs));
        if (ElectricalCircuit::Get (circuitId).IsErr ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The 'circuitId' is not an electrical circuit."));
            continue;
        }

        const ACAPI::MEP::UniqueID uniqueId = Adapter::UniqueID (GetGuidFromObjectState (*elementId));
        ACAPI::Result<void> modifyResult = [&]() -> ACAPI::Result<void> {
            ACAPI::Result<ElectricalDevice> device = ElectricalDevice::Get (uniqueId);
            if (device.IsOk ()) {
                return device->Modify ([&](ElectricalDevice::Modifier& modifier) {
                    modifier.ConnectToCircuit (circuitId);
                }, "Connect Electrical Device to Circuit");
            }
            ACAPI::Result<ElectricalPanel> panel = ElectricalPanel::Get (uniqueId);
            if (panel.IsOk ()) {
                return panel->Modify ([&](ElectricalPanel::Modifier& modifier) {
                    modifier.ConnectToCircuit (circuitId);
                }, "Connect Electrical Panel to Circuit");
            }
            return { panel.UnwrapErr (), panel.Token () };
        } ();

        if (!modifyResult.IsErr ()) {
            changeReporter.MarkChanged (GetGuidFromObjectState (*elementId));
        }
        executionResults (modifyResult.IsErr ()
            ? CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, "Failed to connect the element to the circuit. The element must be an electrical device or panel.")
            : CreateSuccessfulExecutionResult ());
    }

    changeReporter.Report ();

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

ModifyElectricalProjectSettingsCommand::ModifyElectricalProjectSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyElectricalProjectSettingsCommand::GetName () const
{
    return "ModifyElectricalProjectSettings";
}

GS::Optional<GS::UniString> ModifyElectricalProjectSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "voltage": {
                "type": "number"
            },
            "clearWiringTypes": {
                "type": "boolean",
                "description": "If true, every wiring type is removed before wiringTypesToAdd is applied; wiringTypesToRemove is then not needed and is ignored."
            },
            "clearLoadClassifications": {
                "type": "boolean",
                "description": "If true, every load classification is removed before loadClassificationsToAdd is applied; loadClassificationsToRemove is then not needed and is ignored."
            },
            "wiringTypesToAdd": {
                "type": "array",
                "items": {
                    "$ref": "#/ElectricalWiringType"
                }
            },
            "wiringTypesToRemove": {
                "type": "array",
                "description": "The names of the wiring types to remove.",
                "items": {
                    "type": "string"
                }
            },
            "loadClassificationsToAdd": {
                "type": "array",
                "items": {
                    "$ref": "#/ElectricalLoadClassification"
                }
            },
            "loadClassificationsToRemove": {
                "type": "array",
                "description": "The names of the load classifications to remove.",
                "items": {
                    "type": "string"
                }
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> ModifyElectricalProjectSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ModifyElectricalProjectSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    ACAPI::Result<ElectricalProjectSettings> settings = GetElectricalProjectSettings (ACAPI_GetToken ());
    if (settings.IsErr ()) {
        return CreateFailedExecutionResult (settings.UnwrapErr ().kind, "Failed to get the electrical project settings.");
    }

    GS::Array<GS::ObjectState> wiringTypesToAdd;
    parameters.Get ("wiringTypesToAdd", wiringTypesToAdd);
    GS::Array<GS::UniString> wiringTypesToRemove;
    parameters.Get ("wiringTypesToRemove", wiringTypesToRemove);
    GS::Array<GS::ObjectState> loadClassificationsToAdd;
    parameters.Get ("loadClassificationsToAdd", loadClassificationsToAdd);
    GS::Array<GS::UniString> loadClassificationsToRemove;
    parameters.Get ("loadClassificationsToRemove", loadClassificationsToRemove);
    bool clearWiringTypes = false;
    parameters.Get ("clearWiringTypes", clearWiringTypes);
    bool clearLoadClassifications = false;
    parameters.Get ("clearLoadClassifications", clearLoadClassifications);

    // Clearing removes every name, so the names to remove are not needed then.
    if (clearWiringTypes) {
        wiringTypesToRemove.Clear ();
    }
    if (clearLoadClassifications) {
        loadClassificationsToRemove.Clear ();
    }

    // Removing an unknown name is reported instead of being silently ignored.
    const std::vector<GS::UniString> wiringTypeNames = clearWiringTypes ? std::vector<GS::UniString> () : settings->GetWiringTypeNames ();
    for (const GS::UniString& name : wiringTypesToRemove) {
        if (!ContainsName (wiringTypeNames, name)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The wiring type '" + name + "' is not defined in the electrical project settings.");
        }
    }
    const std::vector<GS::UniString> loadClassificationNames = clearLoadClassifications ? std::vector<GS::UniString> () : settings->GetLoadClassificationNames ();
    for (const GS::UniString& name : loadClassificationsToRemove) {
        if (!ContainsName (loadClassificationNames, name)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The load classification '" + name + "' is not defined in the electrical project settings.");
        }
    }

    // Archicad accepts the same name twice, so adding an existing name is refused unless it is removed in the same call.
    std::vector<GS::UniString> remainingWiringTypeNames;
    for (const GS::UniString& name : wiringTypeNames) {
        if (!wiringTypesToRemove.Contains (name)) {
            remainingWiringTypeNames.push_back (name);
        }
    }
    for (const GS::ObjectState& wiringType : wiringTypesToAdd) {
        GS::UniString name;
        wiringType.Get ("name", name);
        if (ContainsName (remainingWiringTypeNames, name)) {
            return CreateFailedExecutionResult (APIERR_NAMEALREADYUSED, "The wiring type '" + name + "' already exists in the electrical project settings.");
        }
        remainingWiringTypeNames.push_back (name);
    }
    std::vector<GS::UniString> remainingLoadClassificationNames;
    for (const GS::UniString& name : loadClassificationNames) {
        if (!loadClassificationsToRemove.Contains (name)) {
            remainingLoadClassificationNames.push_back (name);
        }
    }
    for (const GS::ObjectState& loadClassification : loadClassificationsToAdd) {
        GS::UniString name;
        loadClassification.Get ("name", name);
        if (ContainsName (remainingLoadClassificationNames, name)) {
            return CreateFailedExecutionResult (APIERR_NAMEALREADYUSED, "The load classification '" + name + "' already exists in the electrical project settings.");
        }
        remainingLoadClassificationNames.push_back (name);
    }

    std::optional<ACAPI::Error> removeError;
    ACAPI::Result<void> modifyResult = settings->Modify ([&](ElectricalProjectSettings::Modifier& modifier) {
        double voltage = 0.0;
        if (parameters.Get ("voltage", voltage)) {
            modifier.SetVoltage (voltage);
        }
        // Clearing and removals first, so that a wiring type or load classification can be replaced in one call.
        if (clearWiringTypes) {
            modifier.ClearWiringTypes ();
        }
        if (clearLoadClassifications) {
            modifier.ClearLoadClassifications ();
        }
        for (const GS::UniString& name : wiringTypesToRemove) {
            ACAPI::Result<void> result = modifier.RemoveWiringType (name);
            if (result.IsErr () && !removeError.has_value ()) {
                removeError = result.UnwrapErr ();
            }
        }
        for (const GS::UniString& name : loadClassificationsToRemove) {
            ACAPI::Result<void> result = modifier.RemoveLoadClassification (name);
            if (result.IsErr () && !removeError.has_value ()) {
                removeError = result.UnwrapErr ();
            }
        }
        for (const GS::ObjectState& wiringType : wiringTypesToAdd) {
            GS::UniString name;
            double crossSectionalArea = 0.0;
            wiringType.Get ("name", name);
            wiringType.Get ("crossSectionalArea", crossSectionalArea);
            modifier.AddWiringType (name, crossSectionalArea);
        }
        for (const GS::ObjectState& loadClassification : loadClassificationsToAdd) {
            GS::UniString name;
            double demandFactor = 0.0;
            loadClassification.Get ("name", name);
            loadClassification.Get ("demandFactor", demandFactor);
            modifier.AddLoadClassification (name, demandFactor);
        }
    }, "Modify Electrical Project Settings");

    if (removeError.has_value ()) {
        return CreateFailedExecutionResult (removeError->kind, "Failed to remove a wiring type or load classification.");
    }
    if (modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, "Failed to modify the electrical project settings.");
    }
    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, ElectricalRequiresArchicad30);
#endif
}

#ifdef ServerMainVers_2900

static GS::ObjectState CreateMEPIdObjectState (const char* idFieldName, const ACAPI::MEP::UniqueID& id)
{
    return CreateIdObjectState (idFieldName, MEPUniqueIDToAPIGuid (id));
}

// IsEditable returns an ACAPI::Result<void>: it succeeds when the system or group can be modified and fails otherwise.
static std::optional<bool> ToOptionalBool (ACAPI::Result<void> value)
{
    return value.IsOk ();
}

static void AddIsEditable (GS::ObjectState& os, const std::optional<bool>& isEditable)
{
    if (isEditable.has_value ()) {
        os.Add ("isEditable", isEditable.value ());
    }
}

// The routing element (route) an element belongs to: itself when it is one, the route of its routing
// segment when it is a rigid segment.
static std::optional<ACAPI::MEP::UniqueID> GetRouteOfMEPElement (const ACAPI::MEP::UniqueID& elementId)
{
    if (RoutingElement::Get (elementId).IsOk ()) {
        return elementId;
    }
    ACAPI::Result<RigidSegment> rigidSegment = RigidSegment::Get (elementId);
    if (rigidSegment.IsErr ()) {
        return std::nullopt;
    }
    ACAPI::Result<RoutingSegment> routingSegment = RoutingSegment::Get (rigidSegment->GetRoutingSegmentId ());
    if (routingSegment.IsErr ()) {
        return std::nullopt;
    }
    return routingSegment->GetRoutingElementId ();
}

static GS::ObjectState CreatePhysicalSystemDetails (const ACAPI::MEP::UniqueID& systemId)
{
    ACAPI::Result<PhysicalSystem> system = PhysicalSystem::Get (systemId);
    if (system.IsErr ()) {
        return CreateErrorResponse (system.UnwrapErr ().kind, "Failed to get the physical system.");
    }
    GS::ObjectState systemOs;
    systemOs.Add ("physicalSystemId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (systemId)));
    systemOs.Add ("name", system->GetName ());
    AddIsEditable (systemOs, ToOptionalBool (system->IsEditable ()));
    const std::optional<ACAPI::MEP::UniqueID> rootElementId = system->GetRootElementId ();
    if (rootElementId.has_value ()) {
        systemOs.Add ("rootElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (rootElementId.value ())));
        // Archicad keeps a rigid segment of the route that was given as the root, which
        // GetMEPRoutingElements does not read, so the route it belongs to is given too.
        const std::optional<ACAPI::MEP::UniqueID> rootRoutingElementId = GetRouteOfMEPElement (rootElementId.value ());
        if (rootRoutingElementId.has_value ()) {
            systemOs.Add ("rootRoutingElementId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (rootRoutingElementId.value ())));
        }
    }
    const API_Guid systemCategoryGuid = GetAttributeGuidFromIndex (API_MEPSystemID, system->GetSystemCategory ());
    if (systemCategoryGuid != APINULLGuid) {
        systemOs.Add ("mepSystemId", CreateGuidObjectState (systemCategoryGuid));
    }
    return systemOs;
}

static bool ContainsMEPId (const std::vector<ACAPI::MEP::UniqueID>& ids, const ACAPI::MEP::UniqueID& id)
{
    for (const ACAPI::MEP::UniqueID& other : ids) {
        if (other.GetGuid () == id.GetGuid ()) {
            return true;
        }
    }
    return false;
}

// A physical system does not tell its group, so the group is the one that lists the system.
static std::optional<ACAPI::MEP::UniqueID> FindSystemGroupOfPhysicalSystem (const ACAPI::MEP::UniqueID& systemId)
{
    ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> groupIds = GetSystemGroupIDs ();
    if (groupIds.IsErr ()) {
        return std::nullopt;
    }
    for (const ACAPI::MEP::UniqueID& groupId : groupIds.Unwrap ()) {
        ACAPI::Result<SystemGroup> group = SystemGroup::Get (groupId);
        if (group.IsErr ()) {
            continue;
        }
        for (const ACAPI::MEP::UniqueID& groupSystemId : group->GetSystemIDs ()) {
            if (groupSystemId.GetGuid () == systemId.GetGuid ()) {
                return groupId;
            }
        }
    }
    return std::nullopt;
}

#else

// Only the pre-Archicad 29 branches use it; on Archicad 29 it would be an unused variable.
static const char* MEPSystemsRequireArchicad29 = "This command requires Archicad 29 or newer.";

#endif

GetMEPSystemGroupsCommand::GetMEPSystemGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPSystemGroupsCommand::GetName () const
{
    return "GetMEPSystemGroups";
}

GS::Optional<GS::UniString> GetMEPSystemGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "systemGroups": {
                "type": "array",
                "description": "The system groups of the project with their physical systems.",
                "items": {
                    "$ref": "#/MEPSystemGroupDetailsOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "systemGroups"
        ]
    })";
}

GS::ObjectState GetMEPSystemGroupsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> groupIds = GetSystemGroupIDs ();
    if (groupIds.IsErr ()) {
        return CreateErrorResponse (groupIds.UnwrapErr ().kind, "Failed to get the system groups.");
    }

    GS::ObjectState response;
    const auto& systemGroups = response.AddList<GS::ObjectState> ("systemGroups");
    for (const ACAPI::MEP::UniqueID& groupId : groupIds.Unwrap ()) {
        ACAPI::Result<SystemGroup> group = SystemGroup::Get (groupId);
        if (group.IsErr ()) {
            systemGroups (CreateErrorResponse (group.UnwrapErr ().kind, "Failed to get the system group."));
            continue;
        }
        GS::ObjectState groupOs;
        groupOs.Add ("systemGroupId", CreateGuidObjectState (MEPUniqueIDToAPIGuid (groupId)));
        groupOs.Add ("name", group->GetName ());
        AddIsEditable (groupOs, ToOptionalBool (group->IsEditable ()));
        const auto& physicalSystems = groupOs.AddList<GS::ObjectState> ("physicalSystems");
        for (const ACAPI::MEP::UniqueID& systemId : group->GetSystemIDs ()) {
            physicalSystems (CreatePhysicalSystemDetails (systemId));
        }
        systemGroups (groupOs);
    }
    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

CreateMEPSystemGroupsCommand::CreateMEPSystemGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateMEPSystemGroupsCommand::GetName () const
{
    return "CreateMEPSystemGroups";
}

GS::Optional<GS::UniString> CreateMEPSystemGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "systemGroupsData": {
                "type": "array",
                "description": "Array of data to create system groups.",
                "items": {
                    "$ref": "#/MEPSystemGroupData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "systemGroupsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateMEPSystemGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "systemGroups": {
                "type": "array",
                "items": {
                    "$ref": "#/MEPSystemGroupIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "systemGroups"
        ]
    })";
}

GS::ObjectState CreateMEPSystemGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> systemGroupsData;
    if (!parameters.Get ("systemGroupsData", systemGroupsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'systemGroupsData' parameter.");
    }

    GS::ObjectState response;
    const auto& systemGroups = response.AddList<GS::ObjectState> ("systemGroups");
    for (const GS::ObjectState& groupData : systemGroupsData) {
        GS::UniString name;
        if (!groupData.Get ("name", name) || name.IsEmpty ()) {
            // Archicad makes a group without a name, which ModifyMEPSystemGroups then cannot give it.
            systemGroups (CreateErrorResponse (APIERR_BADPARS, "The 'name' parameter is missing or empty."));
            continue;
        }
        // A system group does not tell its own id, so the new id is the one that was not there before.
        ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> idsBefore = GetSystemGroupIDs ();
        ACAPI::Result<SystemGroup> group = CreateSystemGroup (name, "Create MEP System Group");
        if (group.IsErr ()) {
            systemGroups (CreateErrorResponse (group.UnwrapErr ().kind, "Failed to create the system group."));
            continue;
        }
        ACAPI::Result<std::vector<ACAPI::MEP::UniqueID>> idsAfter = GetSystemGroupIDs ();
        std::optional<ACAPI::MEP::UniqueID> newGroupId;
        if (idsBefore.IsOk () && idsAfter.IsOk ()) {
            for (const ACAPI::MEP::UniqueID& id : idsAfter.Unwrap ()) {
                if (!ContainsMEPId (idsBefore.Unwrap (), id)) {
                    newGroupId = id;
                }
            }
        }
        if (!newGroupId.has_value ()) {
            systemGroups (CreateErrorResponse (APIERR_GENERAL, "The system group was created, but its id could not be found."));
            continue;
        }
        systemGroups (CreateMEPIdObjectState ("systemGroupId", newGroupId.value ()));
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

CreateMEPPhysicalSystemsCommand::CreateMEPPhysicalSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateMEPPhysicalSystemsCommand::GetName () const
{
    return "CreateMEPPhysicalSystems";
}

GS::Optional<GS::UniString> CreateMEPPhysicalSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "physicalSystemsData": {
                "type": "array",
                "description": "Array of data to create physical systems.",
                "items": {
                    "$ref": "#/MEPPhysicalSystemData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "physicalSystemsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateMEPPhysicalSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "physicalSystems": {
                "type": "array",
                "items": {
                    "$ref": "#/MEPPhysicalSystemIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "physicalSystems"
        ]
    })";
}

#ifdef ServerMainVers_2900
// The root element of a physical system that Archicad left out of it, read back after a change:
// Archicad keeps only the elements of the physical system's MEP system category in it, so a root of
// another category drops out (mep_system_groups_and_physical_systems.json: Archicad 29 INT, #3814, and Archicad 30 GER and INT).
// What a read-back of the root's membership found.
struct RootMembership {
    bool readBack = false;                          // false when Archicad's answer could not be read
    std::optional<ACAPI::MEP::UniqueID> leftOutRoot; // the root, when it is not in the system
};

static RootMembership ReadRootMembershipOfPhysicalSystem (const ACAPI::MEP::UniqueID& systemId)
{
    RootMembership membership;
    ACAPI::Result<PhysicalSystem> system = PhysicalSystem::Get (systemId);
    if (system.IsErr ()) {
        return membership;
    }
    const std::optional<ACAPI::MEP::UniqueID> root = system->GetRootElementId ();
    if (!root.has_value ()) {
        membership.readBack = true;
        return membership;
    }
    ACAPI::Result<DistributionSystemsGraph> graph = CreateDistributionSystemsGraph ();
    if (graph.IsErr ()) {
        return membership;
    }
    const DistributionSystemsGraph& distributionGraph = *graph;
    ACAPI::Result<std::vector<std::vector<ACAPI::MEP::UniqueID>>> systemIds = PhysicalSystem::FindSystemIdsFromElementIds ({ root.value () }, &distributionGraph);
    if (systemIds.IsErr () || systemIds.Unwrap ().size () != 1) {
        return membership;
    }
    membership.readBack = true;
    for (const ACAPI::MEP::UniqueID& id : systemIds.Unwrap ()[0]) {
        if (id.GetGuid () == systemId.GetGuid ()) {
            return membership;
        }
    }
    membership.leftOutRoot = root;
    return membership;
}

static const char* KeepsOnlyItsCategory = " Archicad keeps only the elements of the physical system's MEP system category (mepSystemId) in it.";
#endif

GS::ObjectState CreateMEPPhysicalSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> physicalSystemsData;
    if (!parameters.Get ("physicalSystemsData", physicalSystemsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'physicalSystemsData' parameter.");
    }

    GS::ObjectState response;
    const auto& physicalSystems = response.AddList<GS::ObjectState> ("physicalSystems");

    {
        for (const GS::ObjectState& systemData : physicalSystemsData) {
            const GS::ObjectState* groupId = systemData.Get ("systemGroupId");
            GS::UniString name;
            systemData.Get ("name", name);
            if (groupId == nullptr) {
                physicalSystems (CreateErrorResponse (APIERR_BADPARS, "Missing 'systemGroupId' parameter."));
                continue;
            }
            ACAPI::Result<SystemGroup> group = SystemGroup::Get (Adapter::UniqueID (GetGuidFromObjectState (*groupId)));
            if (group.IsErr ()) {
                physicalSystems (CreateErrorResponse (APIERR_BADID, "The 'systemGroupId' is not a system group."));
                continue;
            }

            const GS::ObjectState* mepSystemId = systemData.Get ("mepSystemId");
            const API_AttributeIndex systemCategory = mepSystemId != nullptr ? GetAttributeIndexFromGuid (API_MEPSystemID, GetGuidFromObjectState (*mepSystemId)) : ACAPI_CreateAttributeIndex (-1);
            if (mepSystemId != nullptr && systemCategory == ACAPI_CreateAttributeIndex (-1)) {
                physicalSystems (CreateErrorResponse (APIERR_BADID, "The 'mepSystemId' is not an MEP system attribute."));
                continue;
            }

            // Adding through the group gives back the id of the new system.
            std::optional<ACAPI::MEP::UniqueID> newSystemId;
            std::optional<ACAPI::Error> addError;
            ACAPI::Result<void> addResult = group->Modify ([&](SystemGroup::Modifier& modifier) {
                ACAPI::Result<ACAPI::MEP::UniqueID> result = modifier.Add (name);
                if (result.IsOk ()) {
                    newSystemId = result.Unwrap ();
                } else {
                    addError = result.UnwrapErr ();
                }
            }, "Create MEP Physical System");
            if (addError.has_value () || addResult.IsErr () || !newSystemId.has_value ()) {
                const GSErrCode errorCode = addError.has_value () ? addError->kind : (addResult.IsErr () ? addResult.UnwrapErr ().kind : APIERR_GENERAL);
                physicalSystems (CreateErrorResponse (errorCode, "Failed to create the physical system."));
                continue;
            }
            ACAPI::Result<PhysicalSystem> system = PhysicalSystem::Get (newSystemId.value ());
            if (system.IsErr ()) {
                physicalSystems (CreateErrorResponse (system.UnwrapErr ().kind, "The physical system was created, but it could not be read back."));
                continue;
            }

            const GS::ObjectState* rootElementId = systemData.Get ("rootElementId");
            if (rootElementId != nullptr || mepSystemId != nullptr) {
                std::optional<ACAPI::Error> setError;
                ACAPI::Result<void> modifyResult = system->Modify ([&](PhysicalSystem::Modifier& modifier) {
                    if (rootElementId != nullptr) {
                        ACAPI::Result<void> result = modifier.SetRootElement (Adapter::UniqueID (GetGuidFromObjectState (*rootElementId)));
                        if (result.IsErr () && !setError.has_value ()) {
                            setError = result.UnwrapErr ();
                        }
                    }
                    if (mepSystemId != nullptr) {
                        ACAPI::Result<void> result = modifier.SetSystemCategory (systemCategory);
                        if (result.IsErr () && !setError.has_value ()) {
                            setError = result.UnwrapErr ();
                        }
                    }
                }, "Set MEP Physical System Data");
                if (setError.has_value () || modifyResult.IsErr ()) {
                    // Do not leave a half set up system behind.
                    static_cast<void> (group->Modify ([&](SystemGroup::Modifier& modifier) {
                        static_cast<void> (modifier.Remove (newSystemId.value ()));
                    }, "Remove MEP Physical System"));
                    physicalSystems (CreateErrorResponse (setError.has_value () ? setError->kind : modifyResult.UnwrapErr ().kind,
                        "The root element or the MEP system could not be set, so the physical system was not created."));
                    continue;
                }
                const RootMembership membership = ReadRootMembershipOfPhysicalSystem (newSystemId.value ());
                if (!membership.readBack || membership.leftOutRoot.has_value ()) {
                    const GS::UniString why = membership.readBack
                        ? "Archicad left the root element " + APIGuidToString (MEPUniqueIDToAPIGuid (membership.leftOutRoot.value ())) + " out of the new physical system." + KeepsOnlyItsCategory
                        : GS::UniString ("Whether the root element is in the new physical system could not be read back.");
                    std::optional<ACAPI::Error> removeError;
                    ACAPI::Result<void> removeResult = group->Modify ([&](SystemGroup::Modifier& modifier) {
                        ACAPI::Result<void> result = modifier.Remove (newSystemId.value ());
                        if (result.IsErr ()) {
                            removeError = result.UnwrapErr ();
                        }
                    }, "Remove MEP Physical System");
                    const bool removed = !removeError.has_value () && removeResult.IsOk () && PhysicalSystem::Get (newSystemId.value ()).IsErr ();
                    physicalSystems (CreateErrorResponse (APIERR_GENERAL, why + (removed
                        ? GS::UniString (" So it was not created.")
                        : " It could not be removed again: its id is " + APIGuidToString (MEPUniqueIDToAPIGuid (newSystemId.value ())) + ".")));
                    continue;
                }
            }

            physicalSystems (CreateMEPIdObjectState ("physicalSystemId", newSystemId.value ()));
        }
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

ModifyMEPSystemGroupsCommand::ModifyMEPSystemGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyMEPSystemGroupsCommand::GetName () const
{
    return "ModifyMEPSystemGroups";
}

GS::Optional<GS::UniString> ModifyMEPSystemGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "systemGroupsData": {
                "type": "array",
                "description": "Array of data to modify system groups.",
                "items": {
                    "$ref": "#/MEPSystemGroupModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "systemGroupsData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyMEPSystemGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyMEPSystemGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> systemGroupsData;
    if (!parameters.Get ("systemGroupsData", systemGroupsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'systemGroupsData' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const GS::ObjectState& groupData : systemGroupsData) {
        const GS::ObjectState* groupId = groupData.Get ("systemGroupId");
        if (groupId == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'systemGroupId' parameter."));
            continue;
        }
        GS::UniString name;
        if (!groupData.Get ("name", name) || name.IsEmpty ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The 'name' parameter is missing or empty."));
            continue;
        }
        ACAPI::Result<SystemGroup> group = SystemGroup::Get (Adapter::UniqueID (GetGuidFromObjectState (*groupId)));
        if (group.IsErr ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The 'systemGroupId' is not a system group."));
            continue;
        }

        std::optional<GSErrCode> setError;
        ACAPI::Result<void> modifyResult = group->Modify ([&](SystemGroup::Modifier& modifier) {
            setError = GetErrorOfCall ([&] () { return modifier.SetName (name); });
        }, "Modify MEP System Group");
        if (setError.has_value () || modifyResult.IsErr ()) {
            executionResults (CreateFailedExecutionResult (setError.has_value () ? setError.value () : modifyResult.UnwrapErr ().kind,
                "Failed to rename the system group."));
            continue;
        }
        executionResults (CreateSuccessfulExecutionResult ());
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

ModifyMEPPhysicalSystemsCommand::ModifyMEPPhysicalSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyMEPPhysicalSystemsCommand::GetName () const
{
    return "ModifyMEPPhysicalSystems";
}

GS::Optional<GS::UniString> ModifyMEPPhysicalSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "physicalSystemsData": {
                "type": "array",
                "description": "Array of data to modify physical systems. Only the given fields are changed.",
                "items": {
                    "$ref": "#/MEPPhysicalSystemModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "physicalSystemsData"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyMEPPhysicalSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyMEPPhysicalSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> physicalSystemsData;
    if (!parameters.Get ("physicalSystemsData", physicalSystemsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'physicalSystemsData' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const GS::ObjectState& systemData : physicalSystemsData) {
        const GS::ObjectState* systemId = systemData.Get ("physicalSystemId");
        if (systemId == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'physicalSystemId' parameter."));
            continue;
        }

        GS::UniString name;
        const bool hasName = systemData.Get ("name", name);
        if (hasName && name.IsEmpty ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The 'name' parameter must not be empty."));
            continue;
        }

        const GS::ObjectState* mepSystemId = systemData.Get ("mepSystemId");
        const API_AttributeIndex systemCategory = mepSystemId != nullptr ? GetAttributeIndexFromGuid (API_MEPSystemID, GetGuidFromObjectState (*mepSystemId)) : ACAPI_CreateAttributeIndex (-1);
        if (mepSystemId != nullptr && systemCategory == ACAPI_CreateAttributeIndex (-1)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The 'mepSystemId' is not an MEP system attribute."));
            continue;
        }

        ACAPI::Result<PhysicalSystem> system = PhysicalSystem::Get (Adapter::UniqueID (GetGuidFromObjectState (*systemId)));
        if (system.IsErr ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The 'physicalSystemId' is not a physical system."));
            continue;
        }

        const GS::ObjectState* rootElementId = systemData.Get ("rootElementId");
        const GS::UniString oldName = system->GetName ();
        const std::optional<ACAPI::MEP::UniqueID> oldRoot = system->GetRootElementId ();
        const API_AttributeIndex oldCategory = system->GetSystemCategory ();
        std::optional<GSErrCode> setError;
        ACAPI::Result<void> modifyResult = system->Modify ([&](PhysicalSystem::Modifier& modifier) {
            if (hasName) {
                setError = GetErrorOfCall ([&] () { return modifier.SetName (name); });
            }
            if (rootElementId != nullptr && !setError.has_value ()) {
                ACAPI::Result<void> result = modifier.SetRootElement (Adapter::UniqueID (GetGuidFromObjectState (*rootElementId)));
                if (result.IsErr ()) {
                    setError = result.UnwrapErr ().kind;
                }
            }
            if (mepSystemId != nullptr && !setError.has_value ()) {
                ACAPI::Result<void> result = modifier.SetSystemCategory (systemCategory);
                if (result.IsErr ()) {
                    setError = result.UnwrapErr ().kind;
                }
            }
        }, "Modify MEP Physical System");
        if (setError.has_value () || modifyResult.IsErr ()) {
            executionResults (CreateFailedExecutionResult (setError.has_value () ? setError.value () : modifyResult.UnwrapErr ().kind,
                "Failed to modify the physical system."));
            continue;
        }
        if (rootElementId != nullptr || mepSystemId != nullptr) {
            const ACAPI::MEP::UniqueID physicalSystemId = Adapter::UniqueID (GetGuidFromObjectState (*systemId));
            const RootMembership membership = ReadRootMembershipOfPhysicalSystem (physicalSystemId);
            if (!membership.readBack || membership.leftOutRoot.has_value ()) {
                GS::UniString why;
                if (membership.readBack) {
                    const std::optional<ACAPI::MEP::UniqueID> route = GetRouteOfMEPElement (membership.leftOutRoot.value ());
                    why = "Archicad left the root element " + APIGuidToString (MEPUniqueIDToAPIGuid (membership.leftOutRoot.value ())) +
                        (route.has_value () ? " (of the route " + APIGuidToString (MEPUniqueIDToAPIGuid (route.value ())) + ")" : GS::UniString ()) +
                        " out of the physical system." + KeepsOnlyItsCategory;
                } else {
                    why = "Whether the root element is still in the physical system could not be read back.";
                }
                // Put the old name, root and category back, and read them back before saying so.
                ACAPI::Result<PhysicalSystem> changed = PhysicalSystem::Get (physicalSystemId);
                if (changed.IsOk ()) {
                    static_cast<void> (changed->Modify ([&](PhysicalSystem::Modifier& modifier) {
                        static_cast<void> (modifier.SetName (oldName));
                        if (oldRoot.has_value ()) {
                            static_cast<void> (modifier.SetRootElement (oldRoot.value ()));
                        }
                        static_cast<void> (modifier.SetSystemCategory (oldCategory));
                    }, "Put Back MEP Physical System"));
                }
                ACAPI::Result<PhysicalSystem> restored = PhysicalSystem::Get (physicalSystemId);
                const std::optional<ACAPI::MEP::UniqueID> restoredRoot = restored.IsOk () ? restored->GetRootElementId () : std::nullopt;
                const bool rootBack = restoredRoot.has_value () == oldRoot.has_value () &&
                    (!oldRoot.has_value () || restoredRoot->GetGuid () == oldRoot->GetGuid ());
                const bool putBack = restored.IsOk () && restored->GetName () == oldName && restored->GetSystemCategory () == oldCategory && rootBack;
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, why + (putBack
                    ? GS::UniString (" The old name, root element and MEP system were put back.")
                    : GS::UniString (" The old name, root element and MEP system could not all be put back: read the physical system with GetMEPSystemGroups."))));
                continue;
            }
        }
        executionResults (CreateSuccessfulExecutionResult ());
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

DeleteMEPPhysicalSystemsCommand::DeleteMEPPhysicalSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteMEPPhysicalSystemsCommand::GetName () const
{
    return "DeleteMEPPhysicalSystems";
}

GS::Optional<GS::UniString> DeleteMEPPhysicalSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "physicalSystems": {
                "type": "array",
                "description": "The physical systems to remove from their system groups. Their member elements are not deleted.",
                "items": {
                    "$ref": "#/MEPPhysicalSystemIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "physicalSystems"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteMEPPhysicalSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeleteMEPPhysicalSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> physicalSystems;
    if (!parameters.Get ("physicalSystems", physicalSystems)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'physicalSystems' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const GS::ObjectState& systemItem : physicalSystems) {
        const GS::ObjectState* systemIdOs = systemItem.Get ("physicalSystemId");
        if (systemIdOs == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'physicalSystemId' parameter."));
            continue;
        }
        const ACAPI::MEP::UniqueID systemId = Adapter::UniqueID (GetGuidFromObjectState (*systemIdOs));
        const std::optional<ACAPI::MEP::UniqueID> groupId = FindSystemGroupOfPhysicalSystem (systemId);
        if (!groupId.has_value ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The 'physicalSystemId' is not a physical system of any system group."));
            continue;
        }
        ACAPI::Result<SystemGroup> group = SystemGroup::Get (groupId.value ());
        if (group.IsErr ()) {
            executionResults (CreateFailedExecutionResult (group.UnwrapErr ().kind, "Failed to get the system group of the physical system."));
            continue;
        }

        std::optional<GSErrCode> removeError;
        ACAPI::Result<void> modifyResult = group->Modify ([&](SystemGroup::Modifier& modifier) {
            removeError = GetErrorOfCall ([&] () { return modifier.Remove (systemId); });
        }, "Delete MEP Physical System");
        if (removeError.has_value () || modifyResult.IsErr ()) {
            executionResults (CreateFailedExecutionResult (removeError.has_value () ? removeError.value () : modifyResult.UnwrapErr ().kind,
                "Failed to remove the physical system from its system group."));
            continue;
        }
        executionResults (CreateSuccessfulExecutionResult ());
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

#ifdef ServerMainVers_2800

// The getters of the MEP tool defaults return a value, an std::optional or an ACAPI::Result of it;
// MEPValueOf gives the value when there is one.
template <typename T>
static std::optional<T> MEPValueOf (const T& value)
{
    return value;
}

template <typename T>
static std::optional<T> MEPValueOf (const std::optional<T>& value)
{
    return value;
}

template <typename T>
static std::optional<T> MEPValueOf (ACAPI::Result<T> value)
{
    if (value.IsErr ()) {
        return std::nullopt;
    }
    return value.Unwrap ();
}

template <typename ValueT>
static void AddMEPNumber (GS::ObjectState& os, const char* fieldName, ValueT&& value)
{
    const auto number = MEPValueOf (std::forward<ValueT> (value));
    if (number.has_value ()) {
        os.Add (fieldName, static_cast<double> (number.value ()));
    }
}

template <typename ValueT>
static void AddMEPTableId (GS::ObjectState& os, const char* fieldName, ValueT&& value)
{
    const auto tableId = MEPValueOf (std::forward<ValueT> (value));
    if (tableId.has_value ()) {
        os.Add (fieldName, tableId.value ().GetGuid ().ToUniString ());
    }
}

static GS::ObjectState CreateRoutingSegmentDefaultDetails (const RoutingSegmentDefault& segmentDefault)
{
    GS::ObjectState segmentOs;
    const auto shape = MEPValueOf (segmentDefault.GetCrossSectionShape ());
    if (shape.has_value ()) {
        segmentOs.Add ("crossSectionShape", ConnectorShapeToString (shape.value ()));
    }
    AddMEPNumber (segmentOs, "crossSectionWidth", segmentDefault.GetCrossSectionWidth ());
    AddMEPNumber (segmentOs, "crossSectionHeight", segmentDefault.GetCrossSectionHeight ());
    const auto referenceId = MEPValueOf (segmentDefault.GetCrossSectionReferenceId ());
    if (referenceId.has_value ()) {
        segmentOs.Add ("crossSectionReferenceId", static_cast<Int32> (referenceId.value ()));
    }
    AddMEPTableId (segmentOs, "preferenceTableId", segmentDefault.GetPreferenceTableId ());
    const auto anchor = MEPValueOf (segmentDefault.GetAnchor ());
    if (anchor.has_value ()) {
        segmentOs.Add ("anchor", AnchorIdToString (anchor.value ()));
    }
    AddMEPNumber (segmentOs, "referenceLineOffsetX", segmentDefault.GetReferenceLineOffsetX ());
    AddMEPNumber (segmentOs, "referenceLineOffsetY", segmentDefault.GetReferenceLineOffsetY ());
    AddMEPNumber (segmentOs, "wallThickness", segmentDefault.GetWallThickness ());
    AddMEPNumber (segmentOs, "flangeSize", segmentDefault.GetFlangeSize ());
    AddMEPEnumName (segmentOs, "connectionStyle", ConnectionStyleNames, segmentDefault.GetConnectionStyle ());
    return segmentOs;
}

static GS::ObjectState CreateRoutingNodeDefaultDetails (const RoutingNodeDefault& nodeDefault)
{
    GS::ObjectState nodeOs;
    AddMEPEnumName (nodeOs, "preferredTransitionPlacement", PreferredTransitionPlacementNames, nodeDefault.GetPreferredTransitionPlacement ());
#ifdef ServerMainVers_2900
    // Archicad 28 calls the elbow default a bend default (RoutingNodeDefault::GetBendDefault); it is
    // not returned there.
    const ElbowDefault elbowDefault = nodeDefault.GetElbowDefault ();
    GS::ObjectState elbowOs;
    AddMEPNumber (elbowOs, "factorRadius", elbowDefault.GetFactorRadius ());
    AddMEPTableId (elbowOs, "preferenceTableId", elbowDefault.GetPreferenceTable ());
    nodeOs.Add ("elbow", elbowOs);
#endif
    const TransitionDefault transitionDefault = nodeDefault.GetTransitionDefault ();
    GS::ObjectState transitionOs;
    AddMEPNumber (transitionOs, "angle", transitionDefault.GetAngle ());
    transitionOs.Add ("offsetY", transitionDefault.GetOffsetY ());
    transitionOs.Add ("offsetZ", transitionDefault.GetOffsetZ ());
#ifdef ServerMainVers_2900
    AddMEPTableId (transitionOs, "preferenceTableId", transitionDefault.GetPreferenceTable ());
#endif
    nodeOs.Add ("transition", transitionOs);
    return nodeOs;
}

static GS::ObjectState CreateRoutingElementDefaultDetails (const RoutingElementDefault& routingElementDefault)
{
    GS::ObjectState routingElementOs;
    routingElementOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (routingElementDefault.GetMEPSystem ()));
    AddMEPTableId (routingElementOs, "branchPreferenceTableId", routingElementDefault.GetBranchPreferenceTableId ());
#ifdef ServerMainVers_2900
    AddMEPEnumName (routingElementOs, "cutPlanePosition", CutPlanePositionNames, routingElementDefault.GetCutPlanePosition ());
    AddMEPEnumName (routingElementOs, "floorPlanDisplayOption", FloorPlanDisplayOptionNames, routingElementDefault.GetFloorPlanDisplayOption ());
    AddMEPEnumName (routingElementOs, "showProjection", ShowProjectionNames, routingElementDefault.GetShowProjection ());
    AddMEPEnumName (routingElementOs, "onStoryVisibility", OnStoryVisibilityNames, routingElementDefault.GetOnStoryVisibility ());
#endif
    routingElementOs.Add ("routingSegment", CreateRoutingSegmentDefaultDetails (routingElementDefault.GetRoutingSegmentDefault ()));
    routingElementOs.Add ("routingNode", CreateRoutingNodeDefaultDetails (routingElementDefault.GetRoutingNodeDefault ()));
    return routingElementOs;
}

// The settings every port default has (PortDefaultBase).
template <typename PortDefaultT>
static void AddPortDefaultBaseDetails (GS::ObjectState& portOs, const PortDefaultT& portDefault)
{
    portOs.Add ("name", portDefault.GetName ());
    portOs.Add ("shape", ConnectorShapeToString (portDefault.GetShape ()));
    portOs.Add ("width", portDefault.GetWidth ());
    portOs.Add ("mepSystemId", CreateMEPSystemIdObjectState (portDefault.GetMEPSystem ()));
#ifdef ServerMainVers_3000
    AddMEPEnumName (portOs, "connectionStyle", ConnectionStyleNames, portDefault.GetConnectionStyle ());
#endif
}

// The library part, the insulation and the ports of a terminal, accessory, fitting, equipment or
// branch default (ElementDefault).
template <typename ElementDefaultT>
static GS::ObjectState CreateMEPElementDefaultDetails (const ElementDefaultT& elementDefault)
{
    GS::ObjectState elementOs;
    elementOs.Add ("libraryPartId", CreateGuidObjectState (elementDefault.GetObjectId ()));
    AddMEPNumber (elementOs, "insulationThickness", elementDefault.GetInsulationThickness ());
    const auto& ports = elementOs.AddList<GS::ObjectState> ("ports");
    const uint32_t portCount = elementDefault.GetPortCount ();
    for (uint32_t portIndex = 0; portIndex < portCount; ++portIndex) {
        ACAPI::Result<Domain> portDomainResult = elementDefault.GetDomainOfPort (portIndex);
        if (portDomainResult.IsErr ()) {
            continue;
        }
        const Domain portDomain = portDomainResult.Unwrap ();

        GS::ObjectState portOs;
        portOs.Add ("index", static_cast<Int32> (portIndex));
        portOs.Add ("domain", DomainToString (portDomain));
        if (portDomain == Domain::Piping) {
            ACAPI::Result<PipingPortDefault> portDefault = elementDefault.GetPipingPortDefault (portIndex);
            if (portDefault.IsErr ()) {
                continue;
            }
            AddPortDefaultBaseDetails (portOs, *portDefault);
            portOs.Add ("diameter", portDefault->GetDiameter ());
            portOs.Add ("wallThickness", portDefault->GetWallThickness ());
            AddMEPEnumName (portOs, "flowDirection", FlowDirectionNames, portDefault->GetFlowDirection ());
#ifdef ServerMainVers_3000
            AddMEPNumber (portOs, "flangeSize", portDefault->GetFlangeSize ());
#endif
        } else if (portDomain == Domain::Ventilation) {
            ACAPI::Result<VentilationPortDefault> portDefault = elementDefault.GetVentilationPortDefault (portIndex);
            if (portDefault.IsErr ()) {
                continue;
            }
            AddPortDefaultBaseDetails (portOs, *portDefault);
            portOs.Add ("height", portDefault->GetHeight ());
            portOs.Add ("wallThickness", portDefault->GetWallThickness ());
            AddMEPEnumName (portOs, "flowDirection", FlowDirectionNames, portDefault->GetFlowDirection ());
#ifdef ServerMainVers_3000
            AddMEPNumber (portOs, "flangeSize", portDefault->GetFlangeSize ());
#endif
        } else {
            ACAPI::Result<CableCarrierPortDefault> portDefault = elementDefault.GetCableCarrierPortDefault (portIndex);
            if (portDefault.IsErr ()) {
                continue;
            }
            AddPortDefaultBaseDetails (portOs, *portDefault);
            portOs.Add ("height", portDefault->GetHeight ());
        }
        ports (portOs);
    }
    return elementOs;
}

// Adds the details of a tool default when Archicad gives one; a default that cannot be created is left out.
template <typename DefaultT, typename CreateDetailsT>
static void AddMEPToolDefault (GS::ObjectState& os, const char* fieldName, ACAPI::Result<DefaultT> toolDefault, CreateDetailsT&& createDetails)
{
    if (toolDefault.IsOk ()) {
        os.Add (fieldName, createDetails (*toolDefault));
    }
}

// The rigid segment default of the routing tool (CreateRigidSegmentDefault).
static GS::ObjectState CreateRigidSegmentDefaultDetails (const RigidSegmentDefault& rigidSegmentDefault)
{
    GS::ObjectState rigidSegmentOs;
    // The shape and size are not read: Archicad 29 has no size getters on the rigid segment default,
    // and on Archicad 28 they stop Archicad with the MEP API assertion "Unhandled shape!" (#2468);
    // the size of a rigid segment comes from the routing segment default (routingElement.routingSegment).
    AddMEPNumber (rigidSegmentOs, "insulationThickness", rigidSegmentDefault.GetInsulationThickness ());
    return rigidSegmentOs;
}

// The MEP element type name (as GetMEPElements gives it) and the domain name of an element; empty
// for an element that does not exist or is not an MEP element.
static GS::UniString GetMEPElementTypeNameOfElement (const API_Guid& elemGuid, GS::UniString& domainName)
{
    API_Elem_Head header = {};
    header.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&header) != NoError) {
        return "";
    }
    domainName = GetMEPElementDomainName (header.type.classID);
    return GetMEPElementTypeName (header.type.classID);
}

template <typename ElementT>
struct MEPElementTypeTag {
    using Type = ElementT;
};

// Calls visit (MEPElementTypeTag<ElementT> {}, settingsName) with ElementT the ACAPI::MEP class of the
// MEP element type typeName (as GetMEPElementTypeName names it) whose settings can be picked up and
// injected, and settingsName its name in an undo step; nothing for any other type. Rigid segments,
// elbows and transitions have PickUpDefault, but nothing can be injected into them.
template <typename Visitor>
static auto VisitMEPElementTypeWithSettings (const GS::UniString& typeName, Visitor&& visit)
    -> std::optional<decltype (visit (MEPElementTypeTag<ACAPI::MEP::RoutingElement> {}, ""))>
{
    if (typeName == "RoutingElement") {
        return visit (MEPElementTypeTag<ACAPI::MEP::RoutingElement> {}, "MEP Routing Element");
    }
    if (typeName == "Terminal") {
        return visit (MEPElementTypeTag<ACAPI::MEP::Terminal> {}, "MEP Terminal");
    }
    if (typeName == "Accessory") {
        return visit (MEPElementTypeTag<ACAPI::MEP::Accessory> {}, "MEP Accessory");
    }
    if (typeName == "Equipment") {
        return visit (MEPElementTypeTag<ACAPI::MEP::Equipment> {}, "MEP Equipment");
    }
    if (typeName == "Fitting") {
        return visit (MEPElementTypeTag<ACAPI::MEP::Fitting> {}, "MEP Fitting");
    }
    if (typeName == "FlexibleSegment") {
        return visit (MEPElementTypeTag<ACAPI::MEP::FlexibleSegment> {}, "MEP Flexible Segment");
    }
    if (typeName == "Branch") {
        return visit (MEPElementTypeTag<ACAPI::MEP::Branch> {}, "MEP Branch");
    }
    if (typeName == "TakeOff") {
        return visit (MEPElementTypeTag<ACAPI::MEP::TakeOff> {}, "MEP Take-Off");
    }
#ifdef ServerMainVers_3000
    if (typeName == "ElectricalPanel") {
        return visit (MEPElementTypeTag<ACAPI::MEP::ElectricalPanel> {}, "Electrical Panel");
    }
    if (typeName == "ElectricalDevice") {
        return visit (MEPElementTypeTag<ACAPI::MEP::ElectricalDevice> {}, "Electrical Device");
    }
#endif
    return std::nullopt;
}

std::optional<GSErrCode> WithPickedUpMEPSettings (const API_Guid& elemGuid, const std::function<GSErrCode (const ACAPI::ElementDefault&)>& func)
{
    GS::UniString domainName;
    const GS::UniString typeName = GetMEPElementTypeNameOfElement (elemGuid, domainName);
    return VisitMEPElementTypeWithSettings (typeName, [&] (auto tag, const char* /*settingsName*/) -> GSErrCode {
        using ElementT = typename decltype (tag)::Type;
        ACAPI::Result<ElementT> element = ElementT::Get (Adapter::UniqueID (elemGuid));
        if (element.IsErr ()) {
            return element.UnwrapErr ().kind;
        }
        return func (element->PickUpDefault ());
    });
}

// Picks up the settings of the source element and injects them into each target, each target in
// its own undo step. Each target has to be of the type and domain of the source.
template <typename ElementT>
static GS::ObjectState TransferMEPSettingsOfType (const API_Guid& sourceGuid, const GS::UniString& typeName, const GS::UniString& domainName, const GS::Array<API_Guid>& targetGuids, const GS::UniString& undoString)
{
    ACAPI::Result<ElementT> source = ElementT::Get (Adapter::UniqueID (sourceGuid));
    if (source.IsErr ()) {
        return CreateErrorResponse (source.UnwrapErr ().kind, "Failed to get the source element.");
    }
    const auto pickedUpDefault = source->PickUpDefault ();

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const API_Guid& targetGuid : targetGuids) {
        GS::UniString targetDomainName;
        if (GetMEPElementTypeNameOfElement (targetGuid, targetDomainName) != typeName || targetDomainName != domainName) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The target element is not of the MEP element type and domain of the source element."));
            continue;
        }
        ACAPI::Result<ElementT> target = ElementT::Get (Adapter::UniqueID (targetGuid));
        if (target.IsErr ()) {
            executionResults (CreateFailedExecutionResult (target.UnwrapErr ().kind, "Failed to get the target element."));
            continue;
        }

        std::optional<GSErrCode> injectError;
        ACAPI::Result<void> modifyResult = target->Modify ([&](typename ElementT::Modifier& modifier) {
            ACAPI::Result<void> injectResult = modifier.Inject (pickedUpDefault);
            if (injectResult.IsErr ()) {
                injectError = injectResult.UnwrapErr ().kind;
            }
        }, undoString);
        if (injectError.has_value () || modifyResult.IsErr ()) {
            executionResults (CreateFailedExecutionResult (injectError.has_value () ? injectError.value () : modifyResult.UnwrapErr ().kind,
                "Failed to inject the settings of the source element."));
            continue;
        }
        executionResults (CreateSuccessfulExecutionResult ());
    }
    return response;
}

#endif

GetMEPToolDefaultsCommand::GetMEPToolDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPToolDefaultsCommand::GetName () const
{
    return "GetMEPToolDefaults";
}

GS::Optional<GS::UniString> GetMEPToolDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "domains": {
                "type": "array",
                "description": "The domains to return the tool defaults of. All three when not given.",
                "items": {
                    "$ref": "#/MEPDomain"
                }
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetMEPToolDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "toolDefaults": {
                "type": "array",
                "description": "The tool defaults of each requested domain, in the order requested.",
                "items": {
                    "$ref": "#/MEPDomainToolDefaults"
                }
            },
            "equipment": {
                "$ref": "#/MEPElementDefaultDetails",
                "description": "The default of the Equipment tool, which has no domain. Left out when Archicad gives none."
            },
            "electricalPanel": {
                "$ref": "#/ElectricalPanelToolDefaults"
            }
        },
        "additionalProperties": false,
        "required": [
            "toolDefaults"
        ]
    })";
}

GS::ObjectState GetMEPToolDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::UniString> domainNames;
    if (!parameters.Get ("domains", domainNames)) {
        domainNames.Push ("Ventilation");
        domainNames.Push ("Piping");
        domainNames.Push ("CableCarrier");
    }

    // The domains are checked before anything is read.
    std::vector<Domain> domains;
    for (const GS::UniString& domainName : domainNames) {
        const std::optional<Domain> domain = DomainFromString (domainName);
        if (!domain.has_value ()) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid value in the 'domains' parameter.");
        }
        domains.push_back (domain.value ());
    }

    // Each Create*Default call gives a copy of the current settings of that tool; nothing is changed.
    GS::ObjectState response;
    const auto& toolDefaults = response.AddList<GS::ObjectState> ("toolDefaults");
    for (const Domain domain : domains) {
        GS::ObjectState domainOs;
        domainOs.Add ("domain", DomainToString (domain));
        AddMEPToolDefault (domainOs, "routingElement", CreateRoutingElementDefault (domain), [] (const RoutingElementDefault& d) {
            return CreateRoutingElementDefaultDetails (d);
        });
        AddMEPToolDefault (domainOs, "rigidSegment", CreateRigidSegmentDefault (domain), [] (const RigidSegmentDefault& d) {
            return CreateRigidSegmentDefaultDetails (d);
        });
        AddMEPToolDefault (domainOs, "branch", CreateBranchDefault (domain), [] (const BranchDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        if (HasFlexibleSegmentTool (domain)) {
            AddMEPToolDefault (domainOs, "flexibleSegment", CreateFlexibleSegmentDefault (domain), [] (const FlexibleSegmentDefault& d) {
                GS::ObjectState flexibleSegmentOs;
                flexibleSegmentOs.Add ("shape", ConnectorShapeToString (d.GetShape ()));
                flexibleSegmentOs.Add ("width", d.GetWidth ());
                flexibleSegmentOs.Add ("height", d.GetHeight ());
                return flexibleSegmentOs;
            });
        }
        AddMEPToolDefault (domainOs, "terminal", CreateTerminalDefault (domain), [] (const TerminalDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        AddMEPToolDefault (domainOs, "accessory", CreateAccessoryDefault (domain), [] (const AccessoryDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        AddMEPToolDefault (domainOs, "fitting", CreateFittingDefault (domain), [] (const FittingDefault& d) {
            return CreateMEPElementDefaultDetails (d);
        });
        toolDefaults (domainOs);
    }
    AddMEPToolDefault (response, "equipment", CreateEquipmentDefault (), [] (const EquipmentDefault& d) {
        return CreateMEPElementDefaultDetails (d);
    });
#ifdef ServerMainVers_3000
    AddMEPToolDefault (response, "electricalPanel", CreateElectricalPanelDefault (), [] (const ElectricalPanelDefault& d) {
        GS::ObjectState panelOs;
        panelOs.Add ("libraryPartId", CreateGuidObjectState (d.GetObjectId ()));
        panelOs.Add ("panelName", d.GetPanelName ());
        panelOs.Add ("circuitNamePrefix", d.GetCircuitNamePrefix ());
        panelOs.Add ("circuitIdStyle", static_cast<Int32> (d.GetCircuitIdStyle ()));
        panelOs.Add ("circuitDefaultCount", static_cast<Int32> (d.GetCircuitDefaultCount ()));
        return panelOs;
    });
#endif

    return response;
#elif defined (ServerMainVers_2700)
    return GetMEPToolDefaultsOfArchicad27 (parameters);
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

TransferMEPSettingsCommand::TransferMEPSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String TransferMEPSettingsCommand::GetName () const
{
    return "TransferMEPSettings";
}

GS::Optional<GS::UniString> TransferMEPSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "sourceElementId": {
                "$ref": "#/ElementId",
                "description": "The MEP element to pick up the settings from: a routing element, terminal, accessory, equipment, fitting, flexible segment, branch, take-off, or (from Archicad 30) electrical panel or device."
            },
            "targetElements": {
                "$ref": "#/Elements",
                "description": "The MEP elements to inject the settings into. Each must be of the type and domain of the source element."
            }
        },
        "additionalProperties": false,
        "required": [
            "sourceElementId",
            "targetElements"
        ]
    })";
}

GS::Optional<GS::UniString> TransferMEPSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState TransferMEPSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    const GS::ObjectState* sourceElementId = parameters.Get ("sourceElementId");
    if (sourceElementId == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'sourceElementId' parameter.");
    }
    GS::Array<GS::ObjectState> targetElements;
    if (!parameters.Get ("targetElements", targetElements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'targetElements' parameter.");
    }

    const API_Guid sourceGuid = GetGuidFromObjectState (*sourceElementId);
    GS::UniString domainName;
    const GS::UniString typeName = GetMEPElementTypeNameOfElement (sourceGuid, domainName);
    GS::Array<API_Guid> targetGuids;
    for (const GS::ObjectState& targetElement : targetElements) {
        targetGuids.Push (GetGuidFromElementsArrayItem (targetElement));
    }

    const std::optional<GS::ObjectState> response = VisitMEPElementTypeWithSettings (typeName, [&] (auto tag, const char* settingsName) {
        using ElementT = typename decltype (tag)::Type;
        return TransferMEPSettingsOfType<ElementT> (sourceGuid, typeName, domainName, targetGuids, GS::UniString::Printf ("Inject %s Settings", settingsName));
    });
    if (response.has_value ()) {
        return *response;
    }
    return CreateErrorResponse (APIERR_BADPARS, "The 'sourceElementId' is not an MEP element whose settings can be transferred.");
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

GetMEPPhysicalSystemsOfElementsCommand::GetMEPPhysicalSystemsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMEPPhysicalSystemsOfElementsCommand::GetName () const
{
    return "GetMEPPhysicalSystemsOfElements";
}

GS::Optional<GS::UniString> GetMEPPhysicalSystemsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetMEPPhysicalSystemsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "physicalSystemsOfElements": {
                "type": "array",
                "description": "The physical systems of each given element, in the order of the elements.",
                "items": {
                    "$ref": "#/MEPPhysicalSystemsOfElement"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "physicalSystemsOfElements"
        ]
    })";
}

GS::ObjectState GetMEPPhysicalSystemsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elements' parameter.");
    }

    std::vector<ACAPI::MEP::UniqueID> elementIds;
    for (const GS::ObjectState& element : elements) {
        elementIds.push_back (Adapter::UniqueID (GetGuidFromElementsArrayItem (element)));
    }

    ACAPI::Result<DistributionSystemsGraph> graph = CreateDistributionSystemsGraph ();
    if (graph.IsErr ()) {
        return CreateErrorResponse (graph.UnwrapErr ().kind, "Failed to create the distribution systems graph.");
    }
    const DistributionSystemsGraph& distributionGraph = *graph;
    ACAPI::Result<std::vector<std::vector<ACAPI::MEP::UniqueID>>> systemIdsOfElements = PhysicalSystem::FindSystemIdsFromElementIds (elementIds, &distributionGraph);
    if (systemIdsOfElements.IsErr ()) {
        return CreateErrorResponse (systemIdsOfElements.UnwrapErr ().kind, "Failed to find the physical systems of the elements.");
    }
    const std::vector<std::vector<ACAPI::MEP::UniqueID>> systemIds = systemIdsOfElements.Unwrap ();
    if (systemIds.size () != elementIds.size ()) {
        return CreateErrorResponse (APIERR_GENERAL, "Archicad did not return the physical systems for each given element.");
    }

    GS::ObjectState response;
    const auto& physicalSystemsOfElements = response.AddList<GS::ObjectState> ("physicalSystemsOfElements");
    for (const std::vector<ACAPI::MEP::UniqueID>& systemIdsOfElement : systemIds) {
        GS::ObjectState elementOs;
        const auto& physicalSystemIds = elementOs.AddList<GS::ObjectState> ("physicalSystemIds");
        for (const ACAPI::MEP::UniqueID& systemId : systemIdsOfElement) {
            physicalSystemIds (CreateGuidObjectState (MEPUniqueIDToAPIGuid (systemId)));
        }
        physicalSystemsOfElements (elementOs);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, MEPSystemsRequireArchicad29);
#endif
}

#ifdef ServerMainVers_2800

// The orientation at one end of a flexible segment: the given one, or else the direction from the
// point 'from' to the point 'to', with a horizontal rotation vector perpendicular to it (the
// rotation (0, 1, 0) of the direction (1, 0, 0), as CreateMEPElements uses).
static Orientation GetFlexibleSegmentEndOrientation (const GS::ObjectState* orientationOs, const API_Coord3D& from, const API_Coord3D& to)
{
    if (orientationOs != nullptr) {
        Orientation orientation = { { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 } };
        const GS::ObjectState* directionOs = orientationOs->Get ("direction");
        if (directionOs != nullptr) {
            const API_Coord3D direction = Get3DCoordinateFromObjectState (*directionOs);
            orientation.direction = { direction.x, direction.y, direction.z };
        }
        const GS::ObjectState* rotationOs = orientationOs->Get ("rotation");
        if (rotationOs != nullptr) {
            const API_Coord3D rotation = Get3DCoordinateFromObjectState (*rotationOs);
            orientation.rotation = { rotation.x, rotation.y, rotation.z };
        }
        return orientation;
    }

    const API_Coord3D direction = GetNormalizedMEPVector (API_Coord3D { to.x - from.x, to.y - from.y, to.z - from.z }, API_Coord3D { 1.0, 0.0, 0.0 });
    // The cross product of the up vector (0, 0, 1) and the direction.
    const API_Coord3D rotation = GetNormalizedMEPVector (API_Coord3D { -direction.y, direction.x, 0.0 }, API_Coord3D { 0.0, 1.0, 0.0 });
    return Orientation { { direction.x, direction.y, direction.z }, { rotation.x, rotation.y, rotation.z } };
}

// Places one flexible segment of CreateMEPFlexibleSegments given by its 'polyline'; gives its element id or the error.
static GS::ObjectState PlaceMEPFlexibleSegmentPolyline (const GS::ObjectState& flexibleSegmentData, Domain domain)
{
    if (flexibleSegmentData.Contains ("controlPoints")) {
        return CreateErrorResponse (APIERR_BADPARS, "Give either 'controlPoints' or 'polyline', not both.");
    }
    GS::Array<GS::ObjectState> parts;
    flexibleSegmentData.Get ("polyline", parts);
    GS::UniString polylineError;
    const std::optional<FlexibleSegmentPolyline> polyline = GetFlexibleSegmentPolyline (parts, polylineError);
    if (!polyline.has_value ()) {
        return CreateErrorResponse (APIERR_BADPARS, polylineError);
    }

    ACAPI::Result<FlexibleSegmentDefault> flexibleSegmentDefault = CreateFlexibleSegmentDefault (domain);
    if (flexibleSegmentDefault.IsErr ()) {
        return CreateErrorResponse (flexibleSegmentDefault.UnwrapErr ().kind, "Failed to create the flexible segment default." + MEPDomainUnavailableNote ());
    }
    ACAPI::Result<ACAPI::MEP::UniqueID> newElementId = flexibleSegmentDefault->PlacePolyline (polyline.value (),
        GetOptionalMEPVector (flexibleSegmentData, "startDirection"), GetOptionalMEPVector (flexibleSegmentData, "endDirection"));
    if (newElementId.IsErr ()) {
        const ACAPI::Error error = newElementId.UnwrapErr ();
        GS::UniString message ("Failed to place the flexible segment polyline. Its parts must alternate between lines and splines and connect at their ends, a direction can only be given at a spline end, and Archicad places polylines in the Piping domain only.");
        if (!error.text.empty ()) {
            message += GS::UniString (" Archicad: ") + error.text.c_str ();
        }
        return CreateErrorResponse (error.kind, message);
    }
    return CreateElementIdObjectState (MEPUniqueIDToAPIGuid (newElementId.Unwrap ()));
}

#endif

CreateMEPFlexibleSegmentsCommand::CreateMEPFlexibleSegmentsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateMEPFlexibleSegmentsCommand::GetName () const
{
    return "CreateMEPFlexibleSegments";
}

GS::Optional<GS::UniString> CreateMEPFlexibleSegmentsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "flexibleSegmentsData": {
                "type": "array",
                "description": "Array of data to place MEP flexible segments with the current settings of the Flexible Segment tool of their domain (see GetMEPToolDefaults).",
                "items": {
                    "$ref": "#/MEPFlexibleSegmentCreationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "flexibleSegmentsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateMEPFlexibleSegmentsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateMEPFlexibleSegmentsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> flexibleSegmentsData;
    if (!parameters.Get ("flexibleSegmentsData", flexibleSegmentsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'flexibleSegmentsData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    // Created in the model whatever window is in front (ModelDatabaseScope).
    const ModelDatabaseScope modelDatabase;
    if (modelDatabase.GetError () != NoError) {
        return CreateErrorResponse (modelDatabase.GetError (), "Failed to make the floor plan the current database, which is needed to create a flexible segment, so nothing was created.");
    }

    ACAPI_CallUndoableCommand ("Create MEP Flexible Segments", [&]() -> GSErrCode {
        for (const GS::ObjectState& flexibleSegmentData : flexibleSegmentsData) {
            GS::UniString domainStr;
            flexibleSegmentData.Get ("domain", domainStr);
            const std::optional<Domain> domain = DomainFromString (domainStr);
            if (!domain.has_value ()) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Invalid 'domain' parameter."));
                continue;
            }
            if (!HasFlexibleSegmentTool (domain.value ())) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Archicad has no Flexible Segment tool in the CableCarrier domain."));
                continue;
            }

            if (flexibleSegmentData.Contains ("polyline")) {
                elements (PlaceMEPFlexibleSegmentPolyline (flexibleSegmentData, domain.value ()));
                continue;
            }

            GS::Array<GS::ObjectState> controlPointsData;
            if (!flexibleSegmentData.Get ("controlPoints", controlPointsData) || controlPointsData.GetSize () < 2) {
                elements (CreateErrorResponse (APIERR_BADPARS, "The 'controlPoints' parameter must contain at least 2 coordinates, or 'polyline' must be given."));
                continue;
            }
            std::vector<API_Coord3D> controlPoints;
            for (const GS::ObjectState& controlPoint : controlPointsData) {
                controlPoints.push_back (Get3DCoordinateFromObjectState (controlPoint));
            }
            const size_t last = controlPoints.size () - 1;
            const Orientation startOrientation = GetFlexibleSegmentEndOrientation (flexibleSegmentData.Get ("startOrientation"), controlPoints[0], controlPoints[1]);
            const Orientation endOrientation = GetFlexibleSegmentEndOrientation (flexibleSegmentData.Get ("endOrientation"), controlPoints[last - 1], controlPoints[last]);

            ACAPI::Result<FlexibleSegmentDefault> flexibleSegmentDefault = CreateFlexibleSegmentDefault (domain.value ());
            if (flexibleSegmentDefault.IsErr ()) {
                elements (CreateErrorResponse (flexibleSegmentDefault.UnwrapErr ().kind, "Failed to create the flexible segment default." + MEPDomainUnavailableNote ()));
                continue;
            }
            ACAPI::Result<ACAPI::MEP::UniqueID> newElementId = flexibleSegmentDefault->Place (controlPoints, startOrientation, endOrientation);
            if (newElementId.IsErr ()) {
                elements (CreateErrorResponse (newElementId.UnwrapErr ().kind, "Failed to place the flexible segment." + MEPDomainUnavailableNote ()));
                continue;
            }

            elements (CreateElementIdObjectState (MEPUniqueIDToAPIGuid (newElementId.Unwrap ())));
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

CreateMEPTakeOffsCommand::CreateMEPTakeOffsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateMEPTakeOffsCommand::GetName () const
{
    return "CreateMEPTakeOffs";
}

GS::Optional<GS::UniString> CreateMEPTakeOffsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "takeOffsData": {
                "type": "array",
                "description": "Array of data to create MEP take-offs on routing segments with the current settings of the Take-Off tool of their domain.",
                "items": {
                    "$ref": "#/MEPTakeOffCreationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "takeOffsData"
        ]
    })";
}

GS::Optional<GS::UniString> CreateMEPTakeOffsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

#ifdef ServerMainVers_2800

// Creates one take-off of CreateMEPTakeOffs; gives its element id or the error of the item.
static GS::ObjectState CreateMEPTakeOff (const GS::ObjectState& takeOffData)
{
    const GS::ObjectState* segmentIdOs = takeOffData.Get ("segmentId");
    if (segmentIdOs == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'segmentId' parameter.");
    }
    double distanceFromBeginning = 0.0;
    if (!takeOffData.Get ("distanceFromBeginning", distanceFromBeginning)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'distanceFromBeginning' parameter.");
    }
    if (distanceFromBeginning < 0.0) {
        return CreateErrorResponse (APIERR_BADPARS, "The 'distanceFromBeginning' parameter must not be negative.");
    }

    // Archicad places take-offs only at quarter turns, so the rotation must be a multiple of pi/2;
    // it is normalized into [0, 2*pi), so a negative rotation or a full turn works too.
    double rotationAroundMainAxis = 0.0;
    if (takeOffData.Get ("rotationAroundMainAxis", rotationAroundMainAxis)) {
        constexpr double halfPi = 1.57079632679489661923;
        const double quarterTurns = rotationAroundMainAxis / halfPi;
        const double roundedQuarterTurns = std::round (quarterTurns);
        if (!std::isfinite (quarterTurns) || std::fabs (quarterTurns - roundedQuarterTurns) > 1e-6) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf (
                "The 'rotationAroundMainAxis' parameter (%.15g) must be a multiple of pi/2, because Archicad places take-offs only at quarter turns.",
                rotationAroundMainAxis));
        }
        const double normalizedQuarterTurns = std::fmod (std::fmod (roundedQuarterTurns, 4.0) + 4.0, 4.0);
        rotationAroundMainAxis = normalizedQuarterTurns * halfPi;
    }

    double length = 0.0;
    const bool hasLength = takeOffData.Get ("length", length);
    if (hasLength && length <= 0.0) {
        return CreateErrorResponse (APIERR_BADPARS, "The 'length' parameter must be positive.");
    }

    // Setting the insulation thickness of a take-off default stops Archicad with a fatal error
    // (TakeOffDefault::SetInsulationThickness, seen in Archicad 30), so it is refused before the call.
    const GS::ObjectState* defaults = takeOffData.Get ("defaults");
    if (defaults != nullptr && defaults->Contains ("insulationThickness")) {
        return CreateErrorResponse (APIERR_BADPARS, "The insulation thickness of a Take-off cannot be set; only 'removeInsulation' is supported.");
    }

    const ACAPI::MEP::UniqueID segmentId = Adapter::UniqueID (GetGuidFromObjectState (*segmentIdOs));
    ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
    if (segment.IsErr ()) {
        return CreateErrorResponse (segment.UnwrapErr ().kind, "The 'segmentId' parameter does not refer to an MEP routing segment.");
    }

    // Archicad places a take-off beyond the segment at its end, so a longer distance is an error.
    ACAPI::Result<RoutingNode> beginNode = RoutingNode::Get (segment->GetBeginNodeId ());
    ACAPI::Result<RoutingNode> endNode = RoutingNode::Get (segment->GetEndNodeId ());
    if (beginNode.IsErr () || endNode.IsErr ()) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to get the begin and end nodes of the segment.");
    }
    const API_Coord3D beginPosition = beginNode->GetPosition ();
    const API_Coord3D endPosition = endNode->GetPosition ();
    const double segmentLength = std::sqrt (
        (endPosition.x - beginPosition.x) * (endPosition.x - beginPosition.x) +
        (endPosition.y - beginPosition.y) * (endPosition.y - beginPosition.y) +
        (endPosition.z - beginPosition.z) * (endPosition.z - beginPosition.z));
    if (distanceFromBeginning > segmentLength + 1e-6) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf (
            "The 'distanceFromBeginning' parameter (%.4f m) is more than the length of the segment (%.4f m).",
            distanceFromBeginning, segmentLength));
    }

    std::optional<Domain> domain;
    GS::UniString domainStr;
    if (takeOffData.Get ("domain", domainStr)) {
        domain = DomainFromString (domainStr);
        if (!domain.has_value ()) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'domain' parameter.");
        }
    } else {
        ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (segment->GetRoutingElementId ());
        if (routingElement.IsErr ()) {
            return CreateErrorResponse (routingElement.UnwrapErr ().kind, "Failed to get the routing element of the segment, give the 'domain' parameter.");
        }
        domain = routingElement->GetDomain ();
    }

    ACAPI::Result<TakeOffDefault> takeOffDefault = CreateTakeOffDefault (domain.value ());
    if (takeOffDefault.IsErr ()) {
        const GS::UniString message = "Failed to get the Take-Off tool settings of the domain " + DomainToString (domain.value ()) + ". Archicad only has Ventilation take-offs.";
        return CreateErrorResponse (takeOffDefault.UnwrapErr ().kind, message);
    }
    if (defaults != nullptr) {
        ACAPI::Result<void> defaultsResult = ApplyMEPElementDefaults (*takeOffDefault, *defaults);
        if (defaultsResult.IsErr ()) {
            return CreateErrorResponse (defaultsResult.UnwrapErr ().kind, "Failed to apply the 'defaults' parameter; nothing was placed.");
        }
    }

    ACAPI::Result<ACAPI::MEP::UniqueID> newElementId = takeOffDefault->Place (segmentId, distanceFromBeginning, rotationAroundMainAxis);
    if (newElementId.IsErr ()) {
        const ACAPI::Error error = newElementId.UnwrapErr ();
        GS::UniString message = GS::UniString::Printf ("Failed to place the take-off on the segment (%.4f m long) of the domain ", segmentLength) + DomainToString (domain.value ()) + ".";
        if (!error.text.empty ()) {
            message += GS::UniString (" Archicad: ") + error.text.c_str ();
        }
        return CreateErrorResponse (error.kind, message);
    }
    const ACAPI::MEP::UniqueID placedId = newElementId.Unwrap ();

    if (hasLength) {
        ACAPI::Result<TakeOff> takeOff = TakeOff::Get (placedId);
        ACAPI::Result<void> modifyResult = takeOff.IsErr () ? ACAPI::Result<void> (takeOff.UnwrapErr (), takeOff.Token ()) : takeOff->Modify ([&](TakeOff::Modifier& modifier) {
            modifier.SetLength (length);
        }, "Set MEP Take-Off Length");
        if (modifyResult.IsErr ()) {
            // The take-off stays placed, so its guid is given in the message to let the caller find it.
            return CreateErrorResponse (modifyResult.UnwrapErr ().kind, GS::UniString::Printf (
                "The take-off with guid %T was placed, but its length could not be set.",
                APIGuidToString (MEPUniqueIDToAPIGuid (placedId)).ToPrintf ()));
        }
    }

    return CreateElementIdObjectState (MEPUniqueIDToAPIGuid (placedId));
}

#endif

GS::ObjectState CreateMEPTakeOffsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> takeOffsData;
    if (!parameters.Get ("takeOffsData", takeOffsData)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'takeOffsData' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    // Created in the model whatever window is in front (ModelDatabaseScope).
    const ModelDatabaseScope modelDatabase;
    if (modelDatabase.GetError () != NoError) {
        return CreateErrorResponse (modelDatabase.GetError (), "Failed to make the floor plan the current database, which is needed to create a take-off, so nothing was created.");
    }

    ACAPI_CallUndoableCommand ("Create MEP Take-Offs", [&]() -> GSErrCode {
        for (const GS::ObjectState& takeOffData : takeOffsData) {
            elements (CreateMEPTakeOff (takeOffData));
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}

#ifdef ServerMainVers_2700

// An MEPOrientation input (its schema requires both vectors).
static Orientation GetMEPOrientationOfInput (const GS::ObjectState& orientationOs)
{
    Orientation orientation = { { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 } };
    const GS::ObjectState* direction = orientationOs.Get ("direction");
    if (direction != nullptr) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (*direction);
        orientation.direction = { coord.x, coord.y, coord.z };
    }
    const GS::ObjectState* rotation = orientationOs.Get ("rotation");
    if (rotation != nullptr) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (*rotation);
        orientation.rotation = { coord.x, coord.y, coord.z };
    }
    return orientation;
}

static GS::UniString MEPErrorText (const GS::UniString& message, const ACAPI::Error& error)
{
    if (error.text.empty ()) {
        return message;
    }
    return message + " Archicad: " + error.text.c_str ();
}

// The changes ModifyMEPElements makes to one element, read and checked before anything is changed.
struct MEPElementChanges {
    const GS::ObjectState*      anchorPoint = nullptr;
    const GS::ObjectState*      orientation = nullptr;
    const GS::ObjectState*      libraryPartId = nullptr;
    bool                        hasControlPoints = false;
    std::vector<API_Coord3D>    controlPoints;
#ifdef ServerMainVers_2800
    std::optional<FlexibleSegmentPolyline> polyline;
#endif
    std::optional<double>       width;
    std::optional<double>       height;
    std::optional<double>       xSize;
    std::optional<double>       ySize;

    bool ChangesPlacement () const
    {
        return anchorPoint != nullptr || orientation != nullptr || libraryPartId != nullptr || xSize.has_value () || ySize.has_value ();
    }
    bool ChangesFlexibleSegment () const
    {
#ifdef ServerMainVers_2800
        if (polyline.has_value ()) {
            return true;
        }
#endif
        return hasControlPoints || width.has_value () || height.has_value ();
    }
};

// Reads the changes of one item of ModifyMEPElements; the failed execution result when they are not valid.
static std::optional<GS::ObjectState> GetMEPElementChanges (const GS::ObjectState& elementData, MEPElementChanges& changes)
{
    changes.anchorPoint = elementData.Get ("anchorPoint");
    changes.orientation = elementData.Get ("orientation");
    changes.libraryPartId = elementData.Get ("libraryPartId");

    if (elementData.Contains ("controlPoints") && elementData.Contains ("polyline")) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Give either 'controlPoints' or 'polyline', not both.");
    }
    GS::Array<GS::ObjectState> controlPointsData;
    if (elementData.Get ("controlPoints", controlPointsData)) {
        if (controlPointsData.GetSize () < 2) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The 'controlPoints' parameter must contain at least 2 coordinates.");
        }
        changes.hasControlPoints = true;
        for (const GS::ObjectState& controlPoint : controlPointsData) {
            changes.controlPoints.push_back (Get3DCoordinateFromObjectState (controlPoint));
        }
    }
    if (elementData.Contains ("polyline")) {
#ifdef ServerMainVers_2800
        GS::Array<GS::ObjectState> parts;
        elementData.Get ("polyline", parts);
        GS::UniString polylineError;
        changes.polyline = GetFlexibleSegmentPolyline (parts, polylineError);
        if (!changes.polyline.has_value ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, polylineError);
        }
#else
        return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "Flexible segments have a 'polyline' from Archicad 28.");
#endif
    }

    double value = 0.0;
    if (elementData.Get ("width", value)) {
        changes.width = value;
    }
    if (elementData.Get ("height", value)) {
        changes.height = value;
    }
    if (elementData.Get ("xSize", value)) {
        changes.xSize = value;
    }
    if (elementData.Get ("ySize", value)) {
        changes.ySize = value;
    }
#ifndef ServerMainVers_3000
    if (changes.xSize.has_value () || changes.ySize.has_value ()) {
        return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "'xSize' and 'ySize' require Archicad 30 or newer.");
    }
#endif
    return std::nullopt;
}

// Changes the control points, polyline (from Archicad 28), width and height of a flexible segment.
static std::optional<GS::ObjectState> ModifyMEPFlexibleSegment (FlexibleSegment& flexibleSegment, const MEPElementChanges& changes)
{
    std::optional<GS::UniString> setterError;
    const auto checkSetter = [&] (const ACAPI::Result<void>& result, const char* what) {
        if (result.IsErr () && !setterError.has_value ()) {
            setterError = MEPErrorText (GS::UniString ("Failed to set the '") + what + "' of the flexible segment.", result.UnwrapErr ());
        }
    };
    ACAPI::Result<void> modifyResult = flexibleSegment.Modify ([&](FlexibleSegment::Modifier& modifier) {
        if (changes.hasControlPoints) {
#ifdef ServerMainVers_2800
            checkSetter (modifier.SetControlPoints (changes.controlPoints), "controlPoints");
#else
            modifier.SetControlPoints (changes.controlPoints);
#endif
        }
#ifdef ServerMainVers_2800
        if (changes.polyline.has_value ()) {
            checkSetter (modifier.SetPolyline (changes.polyline.value ()), "polyline");
        }
#endif
        if (changes.width.has_value ()) {
            checkSetter (modifier.SetWidth (changes.width.value ()), "width");
        }
        if (changes.height.has_value ()) {
            checkSetter (modifier.SetHeight (changes.height.value ()), "height");
        }
    }, "Modify MEP Flexible Segment");
    if (setterError.has_value ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, setterError.value ());
    }
    if (modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, MEPErrorText ("Failed to modify the flexible segment.", modifyResult.UnwrapErr ()));
    }
    return std::nullopt;
}

// Changes the anchor point, orientation, library part and (from Archicad 30) the library part's size of
// a modifiable MEP element (a terminal, accessory, equipment, fitting or flexible segment).
static std::optional<GS::ObjectState> ModifyMEPElementPlacement (ModifiableElement& element, const ACAPI::MEP::UniqueID& elemId, const MEPElementChanges& changes)
{
    std::optional<GS::UniString> setterError;
#ifdef ServerMainVers_3000
    const auto checkSetter = [&] (const ACAPI::Result<void>& result, const char* what) {
        if (result.IsErr () && !setterError.has_value ()) {
            setterError = MEPErrorText (GS::UniString ("Failed to set the '") + what + "' of the MEP element.", result.UnwrapErr ());
        }
    };
#endif
    ACAPI::Result<void> modifyResult = element.Modify ([&](ModifiableElementBase::Modifier& modifier) {
        // The library part first, the placement and the size are meant for the new library part.
        if (changes.libraryPartId != nullptr) {
            modifier.SetObjectId (GetGuidFromObjectState (*changes.libraryPartId));
        }
#ifdef ServerMainVers_3000
        if (changes.xSize.has_value ()) {
            checkSetter (modifier.SetObjectXSize (changes.xSize.value ()), "xSize");
        }
        if (changes.ySize.has_value ()) {
            checkSetter (modifier.SetObjectYSize (changes.ySize.value ()), "ySize");
        }
#endif
        if (changes.anchorPoint != nullptr) {
            modifier.SetAnchorPoint (Get3DCoordinateFromObjectState (*changes.anchorPoint));
        }
        if (changes.orientation != nullptr) {
            modifier.SetOrientation (GetMEPOrientationOfInput (*changes.orientation));
        }
    }, "Modify MEP Element Placement");
    if (setterError.has_value ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, setterError.value ());
    }
    if (modifyResult.IsErr ()) {
        return CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, MEPErrorText ("Failed to modify the placement of the MEP element.", modifyResult.UnwrapErr ()));
    }
    if (changes.libraryPartId != nullptr) {
        // Archicad keeps the old library part when the given one does not exist.
        ACAPI::Result<ModifiableElement> modified = ModifiableElement::Get (elemId);
        if (modified.IsOk () && modified->GetObjectId () != GetGuidFromObjectState (*changes.libraryPartId)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The library part given in 'libraryPartId' was not found, the element keeps its library part. The other changes were made.");
        }
    }
#ifdef ServerMainVers_3000
    if (changes.xSize.has_value () || changes.ySize.has_value ()) {
        // Some library parts calculate their own size and ignore the given one without an error.
        ACAPI::Result<ModifiableElement> modified = ModifiableElement::Get (elemId);
        const double tolerance = 1e-4;
        if (modified.IsOk () &&
            ((changes.xSize.has_value () && std::fabs (modified->GetObjectXSize () - changes.xSize.value ()) > tolerance) ||
             (changes.ySize.has_value () && std::fabs (modified->GetObjectYSize () - changes.ySize.value ()) > tolerance))) {
            return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString (SizeNotApplied) + " The other changes were made.");
        }
    }
#endif
    return std::nullopt;
}

// Makes the changes of one item of ModifyMEPElements. Every element the changes need is looked up
// before anything is changed, so an item with a field that does not fit its element changes nothing.
// The exceptions: Archicad only shows that it did not find a 'libraryPartId', or that the library part
// keeps its own size instead of 'xSize' or 'ySize', after the placement was changed, so those errors
// come after the item's other changes were made.
static GS::ObjectState ModifyMEPElement (const GS::ObjectState& elementData)
{
    const GS::ObjectState* elementId = elementData.Get ("elementId");
    if (elementId == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'elementId' parameter.");
    }
    const ACAPI::MEP::UniqueID elemId = Adapter::UniqueID (GetGuidFromObjectState (*elementId));
    ACAPI::Result<Element> mepElement = Element::Get (elemId);
    if (mepElement.IsErr () || !mepElement->Exists ()) {
        return CreateFailedExecutionResult (APIERR_BADID, "The MEP element was not found.");
    }

    MEPElementChanges changes;
    const std::optional<GS::ObjectState> invalidChanges = GetMEPElementChanges (elementData, changes);
    if (invalidChanges.has_value ()) {
        return invalidChanges.value ();
    }

    ACAPI::Result<FlexibleSegment> flexibleSegment = FlexibleSegment::Get (elemId);
    if (changes.ChangesFlexibleSegment () && flexibleSegment.IsErr ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "'controlPoints', 'polyline', 'width' and 'height' belong to flexible segments, and the element is not one.");
    }
    ACAPI::Result<ModifiableElement> modifiableElement = ModifiableElement::Get (elemId);
    if (changes.ChangesPlacement () && modifiableElement.IsErr ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "'anchorPoint', 'orientation', 'libraryPartId', 'xSize' and 'ySize' belong to terminals, accessories, equipment, fittings and flexible segments, and the element is not one of them.");
    }
    if (changes.ChangesFlexibleSegment ()) {
        const std::optional<GS::ObjectState> failure = ModifyMEPFlexibleSegment (*flexibleSegment.operator-> (), changes);
        if (failure.has_value ()) {
            return failure.value ();
        }
    }
    if (changes.ChangesPlacement ()) {
        const std::optional<GS::ObjectState> failure = ModifyMEPElementPlacement (*modifiableElement.operator-> (), elemId, changes);
        if (failure.has_value ()) {
            return failure.value ();
        }
    }
    return CreateSuccessfulExecutionResult ();
}

#endif

ModifyMEPElementsCommand::ModifyMEPElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyMEPElementsCommand::GetName () const
{
    return "ModifyMEPElements";
}

GS::Optional<GS::UniString> ModifyMEPElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "description": "The MEP elements to modify, each with the fields to change. Only the given fields are changed.",
                "items": {
                    "$ref": "#/MEPElementModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyMEPElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ModifyMEPElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'elements' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // The modified elements are reported to the notification clients as changed (#1825).
    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (elements);

    ACAPI_CallUndoableCommand ("Modify MEP Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& elementData : elements) {
            const GS::ObjectState result = ModifyMEPElement (elementData);
            changeReporter.MarkChangedIfSucceeded (elementData, result);
            executionResults (result);
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

#ifdef ServerMainVers_2800

// How far apart, in meters, RebuildMEPRoutingElements counts points as the same: a node on the
// straight line between its neighbours (removeCollinearNodes), a new node at an old node, a new
// segment along an old one.
static constexpr double RouteGeometryTolerance = 0.001;

static double GetDistance (const API_Coord3D& point1, const API_Coord3D& point2)
{
    const double dx = point1.x - point2.x;
    const double dy = point1.y - point2.y;
    const double dz = point1.z - point2.z;
    return std::sqrt (dx * dx + dy * dy + dz * dz);
}

static double GetDistanceOfPointFromSegment (const API_Coord3D& point, const API_Coord3D& begin, const API_Coord3D& end)
{
    const API_Coord3D direction = { end.x - begin.x, end.y - begin.y, end.z - begin.z };
    const API_Coord3D fromBegin = { point.x - begin.x, point.y - begin.y, point.z - begin.z };
    const double lengthSquare = direction.x * direction.x + direction.y * direction.y + direction.z * direction.z;
    const double ratio = lengthSquare > 0.0
        ? std::clamp ((fromBegin.x * direction.x + fromBegin.y * direction.y + fromBegin.z * direction.z) / lengthSquare, 0.0, 1.0)
        : 0.0;
    const API_Coord3D closest = { begin.x + ratio * direction.x, begin.y + ratio * direction.y, begin.z + ratio * direction.z };
    return GetDistance (point, closest);
}

// Leaves out the inner nodes where the route goes straight on, and the nodes on top of the previous
// one: a node is left out when it, and every node left out since the last kept one, lies within
// RouteGeometryTolerance of the segment from the last kept node to the next node.
static std::vector<API_Coord3D> RemoveCollinearNodes (const std::vector<API_Coord3D>& nodes)
{
    if (nodes.size () < 3) {
        return nodes;
    }
    std::vector<API_Coord3D> keptNodes = { nodes.front () };
    size_t lastKeptIndex = 0;
    for (size_t i = 1; i + 1 < nodes.size (); ++i) {
        bool isOnStraight = true;
        for (size_t j = lastKeptIndex + 1; j <= i && isOnStraight; ++j) {
            isOnStraight = GetDistanceOfPointFromSegment (nodes[j], nodes[lastKeptIndex], nodes[i + 1]) <= RouteGeometryTolerance;
        }
        if (!isOnStraight) {
            keptNodes.push_back (nodes[i]);
            lastKeptIndex = i;
        }
    }
    keptNodes.push_back (nodes.back ());
    return keptNodes;
}

// What RebuildMEPRoutingElements carries over from the old route to the rebuilt one, read before
// the old route is deleted.
struct RoutingElementIdentity {
    API_Elem_Head                                   header = {};
    GS::UniString                                   elementId;
    GS::Array<GS::Pair<API_Guid, API_Guid>>         classificationItems;
    GS::Array<API_Property>                         customPropertyValues;
    std::vector<ACAPI::MEP::UniqueID>               connectedElementIds;
};

static GSErrCode GetRoutingElementIdentity (RoutingElement& routingElement, const API_Guid& routingElementGuid, RoutingElementIdentity& identity)
{
    API_Element element = {};
    element.header.guid = routingElementGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    identity.header = element.header;
    GetElementId (routingElementGuid, identity.elementId);
    ACAPI_Element_GetClassificationItems (routingElementGuid, identity.classificationItems);

    // Only the values set on the element itself; the others follow from the property definitions.
    GS::Array<API_PropertyDefinition> definitions;
    GS::Array<API_Property> properties;
    if (ACAPI_Element_GetPropertyDefinitions (routingElementGuid, API_PropertyDefinitionFilter_UserDefined, definitions) == NoError &&
        ACAPI_Element_GetPropertyValues (routingElementGuid, definitions, properties) == NoError) {
        for (const API_Property& property : properties) {
            if (property.status == API_Property_HasValue && !property.isDefault) {
                identity.customPropertyValues.Push (property);
            }
        }
    }

    for (const std::optional<ACAPI::MEP::UniqueID>& portId : { routingElement.GetLogicallyConnectedPortIdAtRouteBegin (), routingElement.GetLogicallyConnectedPortIdAtRouteEnd () }) {
        if (!portId.has_value ()) {
            continue;
        }
        ACAPI::Result<Port> port = Port::Get (portId.value ());
        if (port.IsOk ()) {
            identity.connectedElementIds.push_back (port->GetMEPElementId ());
        }
    }
    return NoError;
}

#ifdef ServerMainVers_2900
using ElbowOrBendDefault = ElbowDefault;
#else
// Archicad 28 calls the elbows bends.
using ElbowOrBendDefault = BendDefault;
#endif

// A routing segment of a route: where it lies, its guids and every setting a segment can have of
// its own, so the segment of the rebuilt route that lies along it can get them.
struct RoutingSegmentRecord {
    API_Guid                                guid = APINULLGuid;
    API_Coord3D                             begin = {};
    API_Coord3D                             end = {};
    ConnectorShape                          shape = ConnectorShape::Rectangular;
    double                                  width = 0.0;
    double                                  height = 0.0;
    std::optional<uint32_t>                 referenceId;
    std::optional<ACAPI::MEP::UniqueID>     preferenceTableId;
    API_AnchorID                            anchor = APIAnc_MM;
    double                                  referenceLineOffsetX = 0.0;
    double                                  referenceLineOffsetY = 0.0;
    double                                  wallThickness = 0.0;
    ConnectionStyle                         connectionStyle = ConnectionStyle::SimpleBody;
    std::optional<double>                   flangeSize;
    std::optional<RigidSegmentDefault>      rigidSegmentDefault;
    std::vector<API_Guid>                   rigidSegmentGuids;
};

// A routing node of a route: its position, its guids and the settings a node can have of its own.
struct RoutingNodeRecord {
    API_Guid                                guid = APINULLGuid;
    API_Coord3D                             position = {};
    PreferredTransitionPlacement            preferredTransitionPlacement = PreferredTransitionPlacement::LargeToSmall;
    std::optional<ElbowOrBendDefault>       elbowDefault;
    std::optional<TransitionDefault>        transitionDefault;
    std::vector<API_Guid>                   elbowGuids;
    std::vector<API_Guid>                   transitionGuids;
};

static std::vector<API_Guid> ToAPIGuids (const std::vector<ACAPI::MEP::UniqueID>& ids)
{
    std::vector<API_Guid> guids;
    for (const ACAPI::MEP::UniqueID& id : ids) {
        guids.push_back (MEPUniqueIDToAPIGuid (id));
    }
    return guids;
}

static std::optional<RoutingSegmentRecord> GetRoutingSegmentRecord (const ACAPI::MEP::UniqueID& segmentId)
{
    ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
    if (segment.IsErr ()) {
        return std::nullopt;
    }
    ACAPI::Result<RoutingNode> beginNode = RoutingNode::Get (segment->GetBeginNodeId ());
    ACAPI::Result<RoutingNode> endNode = RoutingNode::Get (segment->GetEndNodeId ());
    if (beginNode.IsErr () || endNode.IsErr ()) {
        return std::nullopt;
    }
    RoutingSegmentRecord record;
    record.guid = MEPUniqueIDToAPIGuid (segmentId);
    record.begin = beginNode->GetPosition ();
    record.end = endNode->GetPosition ();
    record.shape = segment->GetCrossSectionShape ();
    record.width = segment->GetCrossSectionWidth ();
    record.height = segment->GetCrossSectionHeight ();
    record.referenceId = ToOptional (segment->GetCrossSectionReferenceId ());
    record.preferenceTableId = segment->GetPreferenceTableId ();
    record.anchor = segment->GetAnchor ();
    record.referenceLineOffsetX = segment->GetReferenceLineOffsetX ();
    record.referenceLineOffsetY = segment->GetReferenceLineOffsetY ();
    record.wallThickness = segment->GetWallThickness ();
    record.connectionStyle = segment->GetConnectionStyle ();
    record.flangeSize = segment->GetFlangeSize ();
    record.rigidSegmentDefault = segment->GetRigidSegmentDefaultParameters ();
    record.rigidSegmentGuids = ToAPIGuids (segment->GetRigidSegmentIds ());
    return record;
}

static std::optional<RoutingNodeRecord> GetRoutingNodeRecord (const ACAPI::MEP::UniqueID& nodeId)
{
    ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
    if (node.IsErr ()) {
        return std::nullopt;
    }
    RoutingNodeRecord record;
    record.guid = MEPUniqueIDToAPIGuid (nodeId);
    record.position = node->GetPosition ();
    record.preferredTransitionPlacement = node->GetPreferredTransitionPlacement ();
#ifdef ServerMainVers_2900
    record.elbowDefault = node->GetElbowDefaultParameters ();
    record.elbowGuids = ToAPIGuids (node->GetElbowIds ());
#else
    record.elbowDefault = node->GetBendDefaultParameters ();
    record.elbowGuids = ToAPIGuids (node->GetBendIds ());
#endif
    record.transitionDefault = node->GetTransitionDefaultParameters ();
    record.transitionGuids = ToAPIGuids (node->GetTransitionIds ());
    return record;
}

static std::vector<RoutingSegmentRecord> GetRoutingSegmentRecords (const RoutingElement& routingElement)
{
    std::vector<RoutingSegmentRecord> records;
    for (const ACAPI::MEP::UniqueID& segmentId : routingElement.GetRoutingSegmentIds ()) {
        std::optional<RoutingSegmentRecord> record = GetRoutingSegmentRecord (segmentId);
        if (record.has_value ()) {
            records.push_back (std::move (record.value ()));
        }
    }
    return records;
}

static std::vector<RoutingNodeRecord> GetRoutingNodeRecords (const RoutingElement& routingElement)
{
    std::vector<RoutingNodeRecord> records;
    for (const ACAPI::MEP::UniqueID& nodeId : routingElement.GetRoutingNodeIds ()) {
        std::optional<RoutingNodeRecord> record = GetRoutingNodeRecord (nodeId);
        if (record.has_value ()) {
            records.push_back (std::move (record.value ()));
        }
    }
    return records;
}

// The length along which the segment from begin to end lies along the old segment: both its ends
// within RouteGeometryTolerance of the old segment's line, overlapping it by more than the
// tolerance. 0 when it does not lie along it.
static double GetOverlapAlongSegment (const API_Coord3D& begin, const API_Coord3D& end, const RoutingSegmentRecord& oldSegment)
{
    const double oldLength = GetDistance (oldSegment.begin, oldSegment.end);
    if (oldLength <= RouteGeometryTolerance) {
        return 0.0;
    }
    const API_Coord3D direction = {
        (oldSegment.end.x - oldSegment.begin.x) / oldLength,
        (oldSegment.end.y - oldSegment.begin.y) / oldLength,
        (oldSegment.end.z - oldSegment.begin.z) / oldLength
    };
    // The position of the point along the old segment's line, and whether it lies on that line.
    const auto project = [&] (const API_Coord3D& point, double& along) {
        const API_Coord3D fromBegin = { point.x - oldSegment.begin.x, point.y - oldSegment.begin.y, point.z - oldSegment.begin.z };
        along = fromBegin.x * direction.x + fromBegin.y * direction.y + fromBegin.z * direction.z;
        const API_Coord3D onLine = { oldSegment.begin.x + along * direction.x, oldSegment.begin.y + along * direction.y, oldSegment.begin.z + along * direction.z };
        return GetDistance (point, onLine) <= RouteGeometryTolerance;
    };
    double beginAlong = 0.0;
    double endAlong = 0.0;
    if (!project (begin, beginAlong) || !project (end, endAlong)) {
        return 0.0;
    }
    const double overlap = std::min (std::max (beginAlong, endAlong), oldLength) - std::max (std::min (beginAlong, endAlong), 0.0);
    return overlap > RouteGeometryTolerance ? overlap : 0.0;
}

// The old segment the segment from begin to end lies along most, and in overlapped every old
// segment it lies along.
static std::optional<size_t> FindOldSegmentLyingAlong (const API_Coord3D& begin, const API_Coord3D& end, const std::vector<RoutingSegmentRecord>& oldSegments, std::vector<size_t>& overlapped)
{
    std::optional<size_t> mostOverlapped;
    double mostOverlap = 0.0;
    overlapped.clear ();
    for (size_t i = 0; i < oldSegments.size (); ++i) {
        const double overlap = GetOverlapAlongSegment (begin, end, oldSegments[i]);
        if (overlap <= 0.0) {
            continue;
        }
        overlapped.push_back (i);
        if (overlap > mostOverlap) {
            mostOverlap = overlap;
            mostOverlapped = i;
        }
    }
    return mostOverlapped;
}

static std::optional<size_t> FindOldNodeAt (const API_Coord3D& position, const std::vector<RoutingNodeRecord>& oldNodes)
{
    for (size_t i = 0; i < oldNodes.size (); ++i) {
        if (GetDistance (position, oldNodes[i].position) <= RouteGeometryTolerance) {
            return i;
        }
    }
    return std::nullopt;
}

static bool HaveSameSize (const RoutingSegmentRecord& segment1, const RoutingSegmentRecord& segment2)
{
    constexpr double SizeTolerance = 1e-6;
    return segment1.shape == segment2.shape &&
        std::fabs (segment1.width - segment2.width) <= SizeTolerance &&
        std::fabs (segment1.height - segment2.height) <= SizeTolerance &&
        segment1.referenceId == segment2.referenceId;
}

// Gives the segment the settings of the old segment: only those that differ, so a value the
// segment's preference table fixes is not set again. Runs inside the caller's undoable command.
static bool SetRoutingSegmentSettings (const ACAPI::MEP::UniqueID& segmentId, const RoutingSegmentRecord& current, const RoutingSegmentRecord& wanted)
{
    constexpr double ValueTolerance = 1e-6;
    const auto differs = [&] (double value1, double value2) { return std::fabs (value1 - value2) > ValueTolerance; };
    const bool preferenceTableDiffers = wanted.preferenceTableId.has_value () &&
        (!current.preferenceTableId.has_value () || MEPUniqueIDToAPIGuid (current.preferenceTableId.value ()) != MEPUniqueIDToAPIGuid (wanted.preferenceTableId.value ()));
    const bool sizeDiffers = preferenceTableDiffers || !HaveSameSize (current, wanted);

    ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
    if (segment.IsErr ()) {
        return false;
    }
    bool allSet = true;
    const auto check = [&] (const ACAPI::Result<void>& result) { allSet &= result.IsOk (); };
    ACAPI::Result<void> result = segment->Modify ([&] (RoutingSegment::Modifier& modifier) {
        // As in CreateMEPRoutingElements: the preference table first, as the reference id is
        // resolved against it, then the shape, then the size.
        if (preferenceTableDiffers) {
            check (modifier.SetPreferenceTableId (wanted.preferenceTableId.value ()));
        }
        if (sizeDiffers) {
            check (modifier.SetCrossSectionShape (wanted.shape));
            if (wanted.shape == ConnectorShape::Circular) {
                // A circular segment refuses a width or height; its reference id gives its size.
                if (wanted.referenceId.has_value ()) {
                    check (modifier.SetCrossSectionReferenceId (wanted.referenceId.value ()));
                }
            } else {
                check (modifier.SetCrossSectionWidth (wanted.width));
                check (modifier.SetCrossSectionHeight (wanted.height));
            }
        }
        if (current.anchor != wanted.anchor) {
            modifier.SetAnchor (wanted.anchor);
        }
        if (differs (current.referenceLineOffsetX, wanted.referenceLineOffsetX)) {
            modifier.SetReferenceLineOffsetX (wanted.referenceLineOffsetX);
        }
        if (differs (current.referenceLineOffsetY, wanted.referenceLineOffsetY)) {
            modifier.SetReferenceLineOffsetY (wanted.referenceLineOffsetY);
        }
        if (differs (current.wallThickness, wanted.wallThickness)) {
            check (modifier.SetWallThickness (wanted.wallThickness));
        }
        if (current.connectionStyle != wanted.connectionStyle) {
            check (modifier.SetConnectionStyle (wanted.connectionStyle));
        }
        if (wanted.flangeSize.has_value () && (!current.flangeSize.has_value () || differs (current.flangeSize.value (), wanted.flangeSize.value ()))) {
            check (modifier.SetFlangeSize (wanted.flangeSize.value ()));
        }
        // The rigid segment settings (insulation, ...) cannot be compared, so they are always set.
        if (wanted.rigidSegmentDefault.has_value ()) {
            check (modifier.SetRigidSegmentDefaultParameters (wanted.rigidSegmentDefault.value ()));
        }
    }, "Rebuild MEP Routing Element");
    return result.IsOk () && allSet;
}

// Gives the node the settings of the old node. Runs inside the caller's undoable command.
static bool SetRoutingNodeSettings (const ACAPI::MEP::UniqueID& nodeId, const RoutingNodeRecord& wanted)
{
    ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
    if (node.IsErr ()) {
        return false;
    }
    bool allSet = true;
    ACAPI::Result<void> result = node->Modify ([&] (RoutingNode::Modifier& modifier) {
        modifier.SetPreferredTransitionPlacement (wanted.preferredTransitionPlacement);
        if (wanted.elbowDefault.has_value ()) {
#ifdef ServerMainVers_2900
            allSet &= modifier.SetElbowDefaultParameters (wanted.elbowDefault.value ()).IsOk ();
#else
            allSet &= modifier.SetBendDefaultParameters (wanted.elbowDefault.value ()).IsOk ();
#endif
        }
        if (wanted.transitionDefault.has_value ()) {
            allSet &= modifier.SetTransitionDefaultParameters (wanted.transitionDefault.value ()).IsOk ();
        }
    }, "Rebuild MEP Routing Element");
    return result.IsOk () && allSet;
}

// Gives every segment of the rebuilt route the settings of the old segment it lies along most, and
// every node those of the old node at its position. A segment along no old segment (a new end, or a
// new path) takes the settings its nearest neighbour along the route took, the one before it first,
// as Archicad continues a route with the size of the segment it is drawn from; only when no segment
// lies along an old one do they keep the route's uncustomized settings. Nodes without an old
// counterpart keep the route's uncustomized settings. Returns the warnings.
static std::vector<GS::UniString> SetPartSettingsFromOldParts (const RoutingElement& rebuilt, const std::vector<RoutingSegmentRecord>& oldSegments, const std::vector<RoutingNodeRecord>& oldNodes)
{
    std::vector<GS::UniString> warnings;
    struct SegmentMatch {
        ACAPI::MEP::UniqueID            id;
        RoutingSegmentRecord            record;
        std::optional<size_t>           oldIndex;
        std::vector<size_t>             overlapped;
    };
    std::vector<SegmentMatch> matches;
    for (const ACAPI::MEP::UniqueID& segmentId : rebuilt.GetRoutingSegmentIds ()) {
        const std::optional<RoutingSegmentRecord> segment = GetRoutingSegmentRecord (segmentId);
        if (!segment.has_value ()) {
            continue;
        }
        SegmentMatch match { segmentId, segment.value (), std::nullopt, {} };
        match.oldIndex = FindOldSegmentLyingAlong (segment->begin, segment->end, oldSegments, match.overlapped);
        matches.push_back (match);
    }
    std::vector<std::optional<size_t>> settingsFrom (matches.size ());
    for (size_t i = 0; i < matches.size (); ++i) {
        settingsFrom[i] = matches[i].oldIndex;
        for (size_t distance = 1; !settingsFrom[i].has_value () && distance < matches.size (); ++distance) {
            if (i >= distance && matches[i - distance].oldIndex.has_value ()) {
                settingsFrom[i] = matches[i - distance].oldIndex;
            } else if (i + distance < matches.size () && matches[i + distance].oldIndex.has_value ()) {
                settingsFrom[i] = matches[i + distance].oldIndex;
            }
        }
    }
    for (size_t i = 0; i < matches.size (); ++i) {
        if (!settingsFrom[i].has_value ()) {
            continue;
        }
        const RoutingSegmentRecord* segment = &matches[i].record;
        const ACAPI::MEP::UniqueID& segmentId = matches[i].id;
        const std::vector<size_t>& overlapped = matches[i].overlapped;
        const RoutingSegmentRecord& oldSegment = oldSegments[settingsFrom[i].value ()];
        const bool liesAlongOtherSizes = std::any_of (overlapped.begin (), overlapped.end (), [&] (size_t j) { return !HaveSameSize (oldSegments[j], oldSegment); });
        if (liesAlongOtherSizes) {
            warnings.push_back (GS::UniString::Printf (
                "Segment %T lies along old segments of different sizes; it took the size and settings of old segment %T, which it overlaps most.",
                APIGuidToString (segment->guid).ToPrintf (), APIGuidToString (oldSegment.guid).ToPrintf ()));
        }
        if (!SetRoutingSegmentSettings (segmentId, *segment, oldSegment)) {
            warnings.push_back (GS::UniString::Printf (
                "Not every setting of old segment %T could be given to segment %T.",
                APIGuidToString (oldSegment.guid).ToPrintf (), APIGuidToString (segment->guid).ToPrintf ()));
        }
    }
    for (const ACAPI::MEP::UniqueID& nodeId : rebuilt.GetRoutingNodeIds ()) {
        ACAPI::Result<RoutingNode> node = RoutingNode::Get (nodeId);
        if (node.IsErr ()) {
            continue;
        }
        const std::optional<size_t> oldIndex = FindOldNodeAt (node->GetPosition (), oldNodes);
        if (oldIndex.has_value () && !SetRoutingNodeSettings (nodeId, oldNodes[oldIndex.value ()])) {
            warnings.push_back (GS::UniString::Printf (
                "Not every setting of old node %T could be given to node %T.",
                APIGuidToString (oldNodes[oldIndex.value ()].guid).ToPrintf (), APIGuidToString (MEPUniqueIDToAPIGuid (nodeId)).ToPrintf ()));
        }
    }
    return warnings;
}

// One item of the guidMap of RebuildMEPRoutingElements; an old part without a new counterpart has
// no newGuid, a new part without an old counterpart no oldGuid.
static GS::ObjectState CreateGuidMapItem (const char* kind, const API_Guid& oldGuid, const API_Guid& newGuid)
{
    GS::ObjectState item ("kind", GS::UniString (kind));
    if (oldGuid != APINULLGuid) {
        item.Add ("oldGuid", APIGuidToString (oldGuid));
    }
    if (newGuid != APINULLGuid) {
        item.Add ("newGuid", APIGuidToString (newGuid));
    }
    return item;
}

// Pairs the old guids with the new ones by index; the leftovers have no counterpart.
static void AddPairedGuids (std::vector<GS::ObjectState>& guidMap, const char* kind, const std::vector<API_Guid>& oldGuids, const std::vector<API_Guid>& newGuids)
{
    for (size_t i = 0; i < std::max (oldGuids.size (), newGuids.size ()); ++i) {
        guidMap.push_back (CreateGuidMapItem (kind,
            i < oldGuids.size () ? oldGuids[i] : APINULLGuid,
            i < newGuids.size () ? newGuids[i] : APINULLGuid));
    }
}

// Maps the parts of the old route to those of the rebuilt one by where they lie: a segment to the
// old segment it lies along most (its rigid segments to the old ones by order when both segments
// have the same ends), a node to the old node at its position (its elbows and transitions to the
// old node's by order). Every old and every new part is listed.
static std::vector<GS::ObjectState> CreatePartsGuidMap (const RoutingElement& rebuilt, const std::vector<RoutingSegmentRecord>& oldSegments, const std::vector<RoutingNodeRecord>& oldNodes)
{
    std::vector<GS::ObjectState> guidMap;
    std::vector<bool> isOldSegmentMapped (oldSegments.size (), false);
    std::vector<bool> areOldRigidSegmentsMapped (oldSegments.size (), false);
    for (const RoutingSegmentRecord& segment : GetRoutingSegmentRecords (rebuilt)) {
        std::vector<size_t> overlapped;
        const std::optional<size_t> oldIndex = FindOldSegmentLyingAlong (segment.begin, segment.end, oldSegments, overlapped);
        if (!oldIndex.has_value ()) {
            guidMap.push_back (CreateGuidMapItem ("Segment", APINULLGuid, segment.guid));
            AddPairedGuids (guidMap, "RigidSegment", {}, segment.rigidSegmentGuids);
            continue;
        }
        const RoutingSegmentRecord& oldSegment = oldSegments[oldIndex.value ()];
        isOldSegmentMapped[oldIndex.value ()] = true;
        guidMap.push_back (CreateGuidMapItem ("Segment", oldSegment.guid, segment.guid));
        const bool hasSameEnds =
            (GetDistance (segment.begin, oldSegment.begin) <= RouteGeometryTolerance && GetDistance (segment.end, oldSegment.end) <= RouteGeometryTolerance) ||
            (GetDistance (segment.begin, oldSegment.end) <= RouteGeometryTolerance && GetDistance (segment.end, oldSegment.begin) <= RouteGeometryTolerance);
        if (hasSameEnds && !areOldRigidSegmentsMapped[oldIndex.value ()]) {
            areOldRigidSegmentsMapped[oldIndex.value ()] = true;
            AddPairedGuids (guidMap, "RigidSegment", oldSegment.rigidSegmentGuids, segment.rigidSegmentGuids);
        } else {
            AddPairedGuids (guidMap, "RigidSegment", {}, segment.rigidSegmentGuids);
        }
    }
    for (size_t i = 0; i < oldSegments.size (); ++i) {
        if (!isOldSegmentMapped[i]) {
            guidMap.push_back (CreateGuidMapItem ("Segment", oldSegments[i].guid, APINULLGuid));
        }
        if (!areOldRigidSegmentsMapped[i]) {
            AddPairedGuids (guidMap, "RigidSegment", oldSegments[i].rigidSegmentGuids, {});
        }
    }

    std::vector<bool> isOldNodeMapped (oldNodes.size (), false);
    for (const RoutingNodeRecord& node : GetRoutingNodeRecords (rebuilt)) {
        std::optional<size_t> oldIndex = FindOldNodeAt (node.position, oldNodes);
        if (oldIndex.has_value () && isOldNodeMapped[oldIndex.value ()]) {
            oldIndex.reset ();
        }
        if (!oldIndex.has_value ()) {
            guidMap.push_back (CreateGuidMapItem ("Node", APINULLGuid, node.guid));
            AddPairedGuids (guidMap, "Elbow", {}, node.elbowGuids);
            AddPairedGuids (guidMap, "Transition", {}, node.transitionGuids);
            continue;
        }
        const RoutingNodeRecord& oldNode = oldNodes[oldIndex.value ()];
        isOldNodeMapped[oldIndex.value ()] = true;
        guidMap.push_back (CreateGuidMapItem ("Node", oldNode.guid, node.guid));
        AddPairedGuids (guidMap, "Elbow", oldNode.elbowGuids, node.elbowGuids);
        AddPairedGuids (guidMap, "Transition", oldNode.transitionGuids, node.transitionGuids);
    }
    for (size_t i = 0; i < oldNodes.size (); ++i) {
        if (!isOldNodeMapped[i]) {
            guidMap.push_back (CreateGuidMapItem ("Node", oldNodes[i].guid, APINULLGuid));
            AddPairedGuids (guidMap, "Elbow", oldNodes[i].elbowGuids, {});
            AddPairedGuids (guidMap, "Transition", oldNodes[i].transitionGuids, {});
        }
    }
    return guidMap;
}

// Gives the rebuilt route the layer, home story, renovation status, element ID, classifications and
// property values of the old one, and connects it to the elements the old one was connected to at
// its ends. Returns the warnings for what could not be carried over.
static std::vector<GS::UniString> CarryOverRoutingElementIdentity (const ACAPI::MEP::UniqueID& rebuiltId, const RoutingElementIdentity& identity)
{
    std::vector<GS::UniString> notCarriedOver;
    const API_Guid rebuiltGuid = MEPUniqueIDToAPIGuid (rebuiltId);

    const GSErrCode layerAndStatusErr = ChangeRoutingElementAndParts (rebuiltId, [&] (const API_Guid& elemGuid) {
        return ChangeHeaderOfElement (elemGuid, [&] (API_Elem_Head& header, API_Element& mask) {
            ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, layer);
            ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, renovationStatus);
            header.layer = identity.header.layer;
            header.renovationStatus = identity.header.renovationStatus;
            return true;
        });
    });
    if (layerAndStatusErr != NoError) {
        notCarriedOver.push_back ("the layer and renovation status");
    }

    if (SetHomeStoryOfMEPElement (rebuiltId, true, identity.header.floorInd).has_value ()) {
        notCarriedOver.push_back ("the home story");
    }

    if (!identity.elementId.IsEmpty () && ChangeElementId (rebuiltGuid, identity.elementId) != NoError) {
        notCarriedOver.push_back ("the element ID");
    }

    for (const auto& systemAndItem : identity.classificationItems) {
        if (ACAPI_Element_AddClassificationItem (rebuiltGuid, systemAndItem.second) != NoError) {
            notCarriedOver.push_back ("a classification");
        }
    }

    if (!identity.customPropertyValues.IsEmpty () && ACAPI_Element_SetProperties (rebuiltGuid, identity.customPropertyValues) != NoError) {
        notCarriedOver.push_back ("the property values");
    }

    for (const ACAPI::MEP::UniqueID& connectedElementId : identity.connectedElementIds) {
        ACAPI::Result<RoutingElement> rebuilt = RoutingElement::Get (rebuiltId);
        bool isConnected = false;
        if (rebuilt.IsOk ()) {
            rebuilt->Modify ([&] (RoutingElement::Modifier& modifier) {
                isConnected = modifier.ConnectLogically (connectedElementId).IsOk ();
            }, "Connect MEP Elements");
        }
        if (!isConnected) {
            notCarriedOver.push_back (GS::UniString::Printf ("the connection to the element with guid %T",
                APIGuidToString (MEPUniqueIDToAPIGuid (connectedElementId)).ToPrintf ()));
        }
    }

    std::vector<GS::UniString> warnings;
    for (const GS::UniString& what : notCarriedOver) {
        warnings.push_back (GS::UniString ("The rebuilt route did not get ") + what + " of the old one.");
    }
    return warnings;
}

// A part Archicad deletes with the route and Place does not make again, so a rebuild would lose it:
// a tee (Branch) at either end, or a take-off on one of its segments.
static std::optional<GS::UniString> FindPartDeletedWithRoute (const RoutingElement& routingElement, const RoutingElementIdentity& identity)
{
    for (const ACAPI::MEP::UniqueID& connectedId : identity.connectedElementIds) {
        if (ACAPI::MEP::Branch::Get (connectedId).IsOk ()) {
            return GS::UniString::Printf ("The route ends at the tee (Branch) %T, which Archicad deletes with the route",
                APIGuidToString (MEPUniqueIDToAPIGuid (connectedId)).ToPrintf ());
        }
    }
    const auto describeTakeOff = [] (const ACAPI::MEP::UniqueID& takeOffId) {
        return GS::UniString::Printf ("The take-off %T sits on the route, and Archicad deletes it with the route",
            APIGuidToString (MEPUniqueIDToAPIGuid (takeOffId)).ToPrintf ());
    };
    std::vector<API_Guid> partGuids;
    double routeRadius = 0.0;       // half the larger side of the route's largest section
    for (const ACAPI::MEP::UniqueID& segmentId : routingElement.GetRoutingSegmentIds ()) {
        partGuids.push_back (MEPUniqueIDToAPIGuid (segmentId));
        ACAPI::Result<RoutingSegment> segment = RoutingSegment::Get (segmentId);
        if (segment.IsErr ()) {
            continue;
        }
        for (const ACAPI::MEP::UniqueID& rigidSegmentId : segment->GetRigidSegmentIds ()) {
            ACAPI::Result<RigidSegment> rigidSegment = RigidSegment::Get (rigidSegmentId);
            if (rigidSegment.IsErr ()) {
                continue;
            }
            for (const ACAPI::MEP::UniqueID& connectedId : rigidSegment->GetDirectConnectedMEPElementIds ()) {
                if (TakeOff::Get (connectedId).IsOk ()) {
                    return describeTakeOff (connectedId);
                }
            }
            partGuids.push_back (MEPUniqueIDToAPIGuid (rigidSegmentId));
            routeRadius = std::max (routeRadius, std::max (rigidSegment->GetWidth (), rigidSegment->GetHeight ()) / 2.0);
        }
    }

#ifndef ServerMainVers_2900
    // Archicad 28 does not list a take-off among the connections of the segment it sits on, and the
    // rebuild deleted it without a word (#3759). So every take-off of the project is asked for its own
    // connections, and for its anchor point, which is on the route or on its surface. One at the first or
    // the last node is where a branch leaves another route, so its place says nothing.
    const std::vector<API_Coord3D> nodes = routingElement.GetPolyLine ();
    GS::Array<API_Guid> externalElements;
    ACAPI_Element_GetElemList (API_ExternalElemID, &externalElements);
    for (const API_Guid& guid : externalElements) {
        const ACAPI::MEP::UniqueID candidateId = Adapter::UniqueID (guid);
        ACAPI::Result<TakeOff> takeOff = TakeOff::Get (candidateId);
        if (takeOff.IsErr ()) {
            continue;
        }
        for (const ACAPI::MEP::UniqueID& connectedId : takeOff->GetDirectConnectedMEPElementIds ()) {
            if (std::find (partGuids.begin (), partGuids.end (), MEPUniqueIDToAPIGuid (connectedId)) != partGuids.end ()) {
                return describeTakeOff (candidateId);
            }
        }
        const API_Coord3D anchor = takeOff->GetAnchorPoint ();
        const double reach = routeRadius + RouteGeometryTolerance;
        if (nodes.empty () || GetDistance (anchor, nodes.front ()) <= reach || GetDistance (anchor, nodes.back ()) <= reach) {
            continue;
        }
        for (size_t i = 1; i < nodes.size (); ++i) {
            if (GetDistanceOfPointFromSegment (anchor, nodes[i - 1], nodes[i]) <= reach) {
                return describeTakeOff (candidateId);
            }
        }
    }
#else
    UNUSED_VARIABLE (partGuids);
    UNUSED_VARIABLE (routeRadius);
#endif
    return std::nullopt;
}

// The Solid Element Operation links of a route and of its parts with a 3D body (rigid segments, elbows,
// transitions), by the guid of the route or part, read before RebuildMEPRoutingElements deletes them.
static std::vector<std::pair<API_Guid, SolidElementLinksOfElement>> GetSolidElementLinksOfRouteAndParts (const API_Guid& routingElementGuid, const std::vector<RoutingSegmentRecord>& segments, const std::vector<RoutingNodeRecord>& nodes)
{
    std::vector<API_Guid> guids { routingElementGuid };
    for (const RoutingSegmentRecord& segment : segments) {
        guids.insert (guids.end (), segment.rigidSegmentGuids.begin (), segment.rigidSegmentGuids.end ());
    }
    for (const RoutingNodeRecord& node : nodes) {
        guids.insert (guids.end (), node.elbowGuids.begin (), node.elbowGuids.end ());
        guids.insert (guids.end (), node.transitionGuids.begin (), node.transitionGuids.end ());
    }
    std::vector<std::pair<API_Guid, SolidElementLinksOfElement>> linksByGuid;
    for (const API_Guid& guid : guids) {
        SolidElementLinksOfElement links;
        GetSolidElementLinksOfElement (guid, links);
        if (!links.operators.IsEmpty () || !links.targets.IsEmpty ()) {
            linksByGuid.emplace_back (guid, links);
        }
    }
    return linksByGuid;
}

// Links the rebuilt route and its parts as the old ones were linked: oldToNew gives the new guid of the
// route and of each part the guidMap pairs with an old one. A link of an old part with no new one, or one
// that Archicad refuses, is named in the returned warnings.
static std::vector<GS::UniString> CarryOverSolidElementLinks (const std::vector<std::pair<API_Guid, SolidElementLinksOfElement>>& linksByOldGuid, const GS::HashTable<API_Guid, API_Guid>& oldToNew)
{
    std::vector<GS::UniString> warnings;
    const auto newGuidOf = [&] (const API_Guid& guid) {
        return oldToNew.ContainsKey (guid) ? oldToNew[guid] : guid;
    };
    for (const auto& oldGuidAndLinks : linksByOldGuid) {
        const API_Guid& oldGuid = oldGuidAndLinks.first;
        const SolidElementLinksOfElement& links = oldGuidAndLinks.second;
        if (!oldToNew.ContainsKey (oldGuid)) {
            warnings.push_back (GS::UniString::Printf ("The Solid Element Operation links of the old part %T, which has no counterpart in the rebuilt route, were not carried over.",
                APIGuidToString (oldGuid).ToPrintf ()));
            continue;
        }
        const API_Guid newGuid = oldToNew[oldGuid];
        for (const SolidElementLink& link : links.operators) {
            if (ACAPI_Element_SolidLink_Create (newGuid, newGuidOf (link.other), link.operation, link.flags) != NoError) {
                warnings.push_back (GS::UniString::Printf ("The Solid Element Operation link cutting %T with operator %T was not carried over.",
                    APIGuidToString (newGuid).ToPrintf (), APIGuidToString (newGuidOf (link.other)).ToPrintf ()));
            }
        }
        for (const SolidElementLink& link : links.targets) {
            if (ACAPI_Element_SolidLink_Create (newGuidOf (link.other), newGuid, link.operation, link.flags) != NoError) {
                warnings.push_back (GS::UniString::Printf ("The Solid Element Operation link cutting %T with operator %T was not carried over.",
                    APIGuidToString (newGuidOf (link.other)).ToPrintf (), APIGuidToString (newGuid).ToPrintf ()));
            }
        }
    }
    return warnings;
}

// Rebuilds one route in RebuildMEPRoutingElements: deletes it and places it again along the given
// nodes, from its own settings, under its own guid when Archicad allows it, and gives its segments
// and nodes the settings of the old ones they lie along or at. Runs inside the caller's undoable
// command. Returns the item of the response: the rebuilt route's id with its guidMap and warnings,
// or an error.
static GS::ObjectState RebuildRoutingElement (const API_Guid& routingElementGuid, const GS::ObjectState& item)
{
    ACAPI::Result<RoutingElement> routingElement = RoutingElement::Get (Adapter::UniqueID (routingElementGuid));
    if (routingElement.IsErr ()) {
        return CreateErrorResponse (routingElement.UnwrapErr ().kind, "The 'routingElementId' is not an MEP routing element.");
    }

    std::vector<API_Coord3D> nodes;
    GS::Array<GS::ObjectState> nodeCoordinates;
    if (item.Get ("nodeCoordinates", nodeCoordinates)) {
        for (const GS::ObjectState& nodeCoordinate : nodeCoordinates) {
            nodes.push_back (Get3DCoordinateFromObjectState (nodeCoordinate));
        }
    } else {
        nodes = routingElement->GetPolyLine ();
    }
    bool removeCollinearNodes = false;
    if (item.Get ("removeCollinearNodes", removeCollinearNodes) && removeCollinearNodes) {
        nodes = RemoveCollinearNodes (nodes);
    }
    bool resetCustomSegments = false;
    item.Get ("resetCustomSegments", resetCustomSegments);
    // The route is deleted before it is placed again, so a route that cannot be placed is refused first.
    if (nodes.size () < 2) {
        return CreateErrorResponse (APIERR_BADPARS, "The route needs at least 2 nodes; nothing was changed.");
    }
    for (size_t i = 1; i < nodes.size (); ++i) {
        if (GetDistance (nodes[i], nodes[i - 1]) <= RouteGeometryTolerance) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf (
                "Node %u lies on node %u, which makes a segment without length; nothing was changed.", static_cast<UInt32> (i), static_cast<UInt32> (i - 1)));
        }
    }

    RoutingElementIdentity identity;
    GSErrCode err = GetRoutingElementIdentity (*routingElement, routingElementGuid, identity);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the routing element; nothing was changed.");
    }
    const std::optional<GS::UniString> lostPart = FindPartDeletedWithRoute (*routingElement, identity);
    if (lostPart.has_value ()) {
        return CreateErrorResponse (APIERR_REFUSEDPAR, lostPart.value () +
            "; nothing was changed. ModifyMEPRoutingElements nodePositions moves the nodes and keeps it.");
    }
    const std::vector<RoutingSegmentRecord> oldSegments = GetRoutingSegmentRecords (*routingElement);
    const std::vector<RoutingNodeRecord> oldNodes = GetRoutingNodeRecords (*routingElement);
    const std::vector<std::pair<API_Guid, SolidElementLinksOfElement>> oldSolidLinks = GetSolidElementLinksOfRouteAndParts (routingElementGuid, oldSegments, oldNodes);

    // The route's own settings, with the uncustomized segment and node settings for every segment
    // and node; the customized ones are given to the parts after placing, unless reset.
    RoutingElementDefault routingElementDefault = routingElement->PickUpDefault ();
    const RoutingSegmentDefault segmentDefault = routingElement->GetRoutingSegmentDefaultParameters ();
    const RoutingNodeDefault nodeDefault = routingElement->GetRoutingNodeDefaultParameters ();
    routingElementDefault.Modify ([&] (RoutingElementDefault::Modifier& modifier) {
        modifier.SetRoutingSegmentDefault (segmentDefault);
        modifier.SetRoutingNodeDefault (nodeDefault);
    });

    err = ACAPI_Element_Delete ({ routingElementGuid });
    if (err != NoError) {
        const GS::UniString reason = DescribeElementEditRefusal (err, identity.header);
        return CreateErrorResponse (err, reason.IsEmpty ()
            ? GS::UniString ("Failed to delete the routing element to rebuild it; nothing was changed.")
            : GS::UniString ("The routing element cannot be rebuilt because ") + reason + "; nothing was changed.");
    }

    // Place takes a guid only for the route (requiredId); its segments, nodes and fittings always
    // get new guids, which the guidMap pairs with the old ones.
    const std::map<UInt32, RoutingSegmentRectangularCrossSectionData> noRectangularCrossSections;
    const std::map<UInt32, RoutingSegmentCircularCrossSectionData> noCircularCrossSections;
    std::optional<ACAPI::MEP::UniqueID> rebuiltId;
    ACAPI::Result<ACAPI::MEP::UniqueID> placedUnderOwnGuid = routingElementDefault.Place (nodes, noRectangularCrossSections, noCircularCrossSections, routingElementGuid);
    if (placedUnderOwnGuid.IsOk ()) {
        rebuiltId = placedUnderOwnGuid.Unwrap ();
    } else {
        // Archicad may keep the guid of the deleted route; then the route gets a new one.
        ACAPI::Result<ACAPI::MEP::UniqueID> placedUnderNewGuid = routingElementDefault.Place (nodes, noRectangularCrossSections, noCircularCrossSections);
        if (placedUnderNewGuid.IsErr ()) {
            return CreateErrorResponse (placedUnderNewGuid.UnwrapErr ().kind,
                "The routing element was deleted but could not be placed again along the nodes; undo the command in Archicad to get it back.");
        }
        rebuiltId = placedUnderNewGuid.Unwrap ();
    }

    std::vector<GS::UniString> warnings;
    if (!resetCustomSegments) {
        ACAPI::Result<RoutingElement> rebuilt = RoutingElement::Get (rebuiltId.value ());
        if (rebuilt.IsOk ()) {
            warnings = SetPartSettingsFromOldParts (*rebuilt, oldSegments, oldNodes);
        } else {
            warnings.push_back ("The settings of the old segments and nodes could not be given to the rebuilt route.");
        }
    }
    for (const GS::UniString& warning : CarryOverRoutingElementIdentity (rebuiltId.value (), identity)) {
        warnings.push_back (warning);
    }

    const API_Guid rebuiltGuid = MEPUniqueIDToAPIGuid (rebuiltId.value ());
    GS::ObjectState result = CreateElementIdObjectState (rebuiltGuid);
    const auto& guidMap = result.AddList<GS::ObjectState> ("guidMap");
    ACAPI::Result<RoutingElement> rebuilt = RoutingElement::Get (rebuiltId.value ());
    GS::HashTable<API_Guid, API_Guid> oldToNew;
    oldToNew.Add (routingElementGuid, rebuiltGuid);
    if (rebuilt.IsOk ()) {
        for (const GS::ObjectState& guidMapItem : CreatePartsGuidMap (*rebuilt, oldSegments, oldNodes)) {
            guidMap (guidMapItem);
            GS::UniString oldGuid;
            GS::UniString newGuid;
            if (guidMapItem.Get ("oldGuid", oldGuid) && guidMapItem.Get ("newGuid", newGuid)) {
                oldToNew.Put (APIGuidFromString (oldGuid.ToCStr ()), APIGuidFromString (newGuid.ToCStr ()));
            }
        }
    } else {
        warnings.push_back ("The parts of the rebuilt route could not be read, so the guidMap is empty.");
    }
    for (const GS::UniString& warning : CarryOverSolidElementLinks (oldSolidLinks, oldToNew)) {
        warnings.push_back (warning);
    }
    if (!warnings.empty ()) {
        const auto& warningList = result.AddList<GS::UniString> ("warnings");
        for (const GS::UniString& warning : warnings) {
            warningList (warning);
        }
    }
    return result;
}

#endif

RebuildMEPRoutingElementsCommand::RebuildMEPRoutingElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RebuildMEPRoutingElementsCommand::GetName () const
{
    return "RebuildMEPRoutingElements";
}

GS::Optional<GS::UniString> RebuildMEPRoutingElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "routingElements": {
                "type": "array",
                "description": "The routing elements to rebuild. Each is deleted and placed again. Every segment, node and fitting gets a new guid (see guidMap); labels, dimensions and other things attached to them are not carried over (their Solid Element Operation links are). Use ModifyMEPRoutingElements nodePositions instead when the node count stays the same: it keeps every guid.",
                "items": {
                    "$ref": "#/MEPRoutingElementRebuildData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "routingElements"
        ]
    })";
}

GS::Optional<GS::UniString> RebuildMEPRoutingElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "description": "One item for each given routing element, in order.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/RebuiltMEPRoutingElement"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState RebuildMEPRoutingElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    GS::Array<GS::ObjectState> routingElements;
    if (!parameters.Get ("routingElements", routingElements)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'routingElements' parameter.");
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    // The rebuilt routes are reported to the notification clients as changed, or as deleted when
    // they got a new guid (#1825).
    ElementChangeReporter changeReporter;

    ACAPI_CallUndoableCommand ("Rebuild MEP Routing Elements", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : routingElements) {
            const GS::ObjectState* routingElementId = item.Get ("routingElementId");
            if (routingElementId == nullptr) {
                elements (CreateErrorResponse (APIERR_BADPARS, "Missing 'routingElementId' parameter."));
                continue;
            }
            const API_Guid routingElementGuid = GetGuidFromObjectState (*routingElementId);
            changeReporter.Add (routingElementGuid);
            elements (RebuildRoutingElement (routingElementGuid, item));
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 28 or newer.");
#endif
}
