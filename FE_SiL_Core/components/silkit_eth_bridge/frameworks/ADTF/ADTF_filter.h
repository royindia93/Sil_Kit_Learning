// =============================================================================
// silkit_eth_bridge / frameworks/ADTF/ADTF_filter.h      ***  DUMMY  ***
//
// Placeholder so the folder layout matches FE_SiL_Core (frameworks/ROS2 + frameworks/ADTF).
// It is NOT built and has NO ADTF code yet: the ADTF wrapper classes of FE_SiL_Core were not
// visible in the notes. When you implement it, copy the pattern of an existing
// components/<node>/frameworks/ADTF filter and:
//   - in the filter's init: create a cSilKitEndpoint exactly like ROS2_node.cpp framework_init()
//   - implement provideEthPayloadFcn() by writing o_EthPayload.data[0] to an ADTF output pin
// =============================================================================
#pragma once

// class cADTFfilter : public <FE_SiL_Core ADTF base class> { ... };   // TODO
