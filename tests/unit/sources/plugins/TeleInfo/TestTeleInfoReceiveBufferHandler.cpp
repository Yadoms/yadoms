#include "stdafx.h"
#include <boost/test/unit_test.hpp>

// Includes needed to compile tested classes
#include "../../../../sources/plugins/TeleInfo/TeleInfoReceiveBufferHandler.h"
#include <../../../../sources/shared/shared/communication/Buffer.hpp>
#include <../../../../sources/shared/shared/communication/IBufferLogger.h>

#include "../../mock/shared/currentTime/DefaultCurrentTimeMock.h"

// Includes needed to compile the test
#include "../../testCommon/serialTeleInfoMessage.h"

using namespace test_common;

class BufferLoggerMock final : public shared::communication::IBufferLogger
{
public:
    BufferLoggerMock() = default;
    ~BufferLoggerMock() override = default;
    BufferLoggerMock(const BufferLoggerMock&) = delete;
    BufferLoggerMock(BufferLoggerMock&&) = delete;
    BufferLoggerMock& operator=(const BufferLoggerMock&) = delete;
    BufferLoggerMock& operator=(BufferLoggerMock&&) = delete;

    void logReceived(const shared::communication::CByteBuffer& data) override
    {
    }

    void logSent(const shared::communication::CByteBuffer& data) override
    {
    }

    std::string msgToString(const shared::communication::CByteBuffer& data) const override
    {
        return "";
    }
};

// A Mock just to gain public visibility of normally protected methods
class CTeleInfoReceiveBufferHandlerMock : public CTeleInfoReceiveBufferHandler
{
public:
    CTeleInfoReceiveBufferHandlerMock(shared::event::CEventHandler& receiveDataEventHandler,
                                      int receiveDataEventId,
                                      const boost::shared_ptr<shared::communication::IBufferLogger>& logger)
        : CTeleInfoReceiveBufferHandler(receiveDataEventHandler,
                                        receiveDataEventId,
                                        logger,
                                        false)
    {
    }

    static bool isCheckSumOk(const std::string& message)
    {
        return CTeleInfoReceiveBufferHandler::isCheckSumOk(message);
    }

    static boost::shared_ptr<std::map<std::string, std::string>> getMessages(const boost::shared_ptr<const std::vector<unsigned char>>& frame)
    {
        return CTeleInfoReceiveBufferHandler::getMessages(frame);
    }
};

BOOST_AUTO_TEST_SUITE(TestTeleInfoReceiveBufferHandler)

    BOOST_AUTO_TEST_CASE(CheckCrc)
    {
        shared::event::CEventHandler eventHandler;
        CTeleInfoReceiveBufferHandlerMock bufferHandler(eventHandler,
                                                        shared::event::kUserFirstId,
                                                        boost::make_shared<BufferLoggerMock>());


        // Too small message
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(""), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk("1"), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk("12"), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk("123"), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk("123"), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(std::string{ test_common::kStartMessage, ' ', test_common::kEndMessage }), false);

        // Empty message
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(std::string{ test_common::kStartMessage, ' ', 0x20, test_common::kEndMessage }), true);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(std::string{ test_common::kStartMessage, ' ', 0x21, test_common::kEndMessage }), false);

        // Message OK
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("OPTARIF BASE 0")), true);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("MOTDETAT 000000 B")), true);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("ADCO 031428097115 @")), true);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("PTEC TH.. $")), true);

        // Wrong CRC
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("OPTARIF BASE 1")), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("MOTDETAT 000000 Z")), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("ADCO 031428097115 5")), false);
        BOOST_CHECK_EQUAL(bufferHandler.isCheckSumOk(test_common::serialTeleInfoMessage::toMessage("PTEC TH.. @")), false);
    }

    BOOST_AUTO_TEST_CASE(GetMessages)
    {
        const auto frame = boost::make_shared<const std::vector<unsigned char>>(test_common::serialTeleInfoMessage::normalizeFrame(
            "5 F<cr><lf>PAPP 00490 .<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006251693 +<cr><lf>PTEC TH.. $<cr><lf>IINST 002 Y<cr><lf>IMAX 025 F<cr><lf>PAPP 00490 .<cr><lf>MOTDETAT 000000 B<cr><etx>"));
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006251693"},
            {"PTEC", "TH.."},
            {"IINST", "002"},
            {"IMAX", "025"},
            {"PAPP", "00490"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandlerMock bufferHandler(evtHandler,
                                                        shared::event::kUserFirstId,
                                                        boost::make_shared<BufferLoggerMock>());

        const auto out = CTeleInfoReceiveBufferHandlerMock::getMessages(frame);
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(Nominal)
    {
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(TwoframesOnePush)
    {
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(TwoframesTwoPush)
    {
        const auto frame1 = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame1));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
        bufferHandler.push(shared::communication::CByteBuffer(frame1));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out1 = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out1 == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(ExtraCharactersbetweenCRetx)
    {
        //*******//
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr>D4R } $<etx>");

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
    }

    BOOST_AUTO_TEST_CASE(ExtraCharactersbetweenstxLf)
    {
        //*******//                                                                                                                                                                                                
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx>D4R } $<lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(ExtraCharactersbeforestx)
    {
        //******************************************************************************************************************************************************************************************************//                                                                                                                                                                                                
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(ExtraCharactersbeforestx2)
    {
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "T 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006251729 +<cr><lf>PTEC TH.. $<cr><lf>IINST 002 Y<cr><lf>IMAX 025 F<cr><lf>PAPP 00460 +<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006251729 +<cr><lf>PTEC TH.. $<cr><lf>IINST 002 Y<cr><lf>IMAX 025 F<cr><lf>PAPP 00450 *<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006251729"},
            {"PTEC", "TH.."},
            {"IINST", "002"},
            {"IMAX", "025"},
            {"PAPP", "00450"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(OneCRCFailed)
    {
        //|// Here the CRC Error
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE Z<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
    }

    BOOST_AUTO_TEST_CASE(MissingCr)
    {
        //|// Missing CR
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
    }

    BOOST_AUTO_TEST_CASE(Multiframe)
    {
        const auto frame1 = serialTeleInfoMessage::normalizeFrame(" B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTA");
        const auto frame2 = serialTeleInfoMessage::normalizeFrame("RIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE ");
        const auto frame3 = serialTeleInfoMessage::normalizeFrame("006238747 0<cr><lf>PTEC TH.. $<cr><lf>I");
        const auto frame4 = serialTeleInfoMessage::normalizeFrame("INST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 0");
        const auto frame5 = serialTeleInfoMessage::normalizeFrame("1940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");

        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);

        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame1));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
        bufferHandler.push(shared::communication::CByteBuffer(frame2));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
        bufferHandler.push(shared::communication::CByteBuffer(frame3));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
        bufferHandler.push(shared::communication::CByteBuffer(frame4));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
        bufferHandler.push(shared::communication::CByteBuffer(frame5));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(Final)
    {
        const auto frame1 = serialTeleInfoMessage::normalizeFrame(
            "<stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr>");
        const auto frame2 = serialTeleInfoMessage::normalizeFrame("<etx>");

        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);
        useTimeMock();

        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame1));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kNoEvent);
        bufferHandler.push(shared::communication::CByteBuffer(frame2));
        auto timeMock = useTimeMock();
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    //
    // This case is a real case found during exploitation
    //

    BOOST_AUTO_TEST_CASE(LfChangeToStx)
    {
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx>PAPP 00160 (<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 006238747 0<cr><lf>PTEC TH.. $<cr><lf>IINST 008 _<cr><lf>IMAX 025 F<cr><lf>PAPP 01940 /<cr><lf>MOTDETAT 000000 B<cr><etx>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "006238747"},
            {"PTEC", "TH.."},
            {"IINST", "008"},
            {"IMAX", "025"},
            {"PAPP", "01940"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);

        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(LfChangeToStx2)
    {
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "<stx>F<cr><lf>PAPP 00280 +<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008453671 -<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00280 +<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008453671 -<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00270 *<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008453671 -<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00270 *<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "008453671"},
            {"PTEC", "TH.."},
            {"IINST", "001"},
            {"IMAX", "025"},
            {"PAPP", "00270"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);

        bufferHandler.activate();
        bufferHandler.push(shared::communication::CByteBuffer(frame));
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

    BOOST_AUTO_TEST_CASE(LastDefault)
    {
        //<stx>F<cr><lf>PAPP 00280 +<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008453671 -<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00280 +<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008453671 -<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00270 *<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008453671 -<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00270 *<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @
        const auto frame = serialTeleInfoMessage::normalizeFrame(
            "@<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008718847 6<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00270 *<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BASE 008718847 6<cr><lf>PTEC TH.. $<cr><lf>IINST 001 X<cr><lf>IMAX 025 F<cr><lf>PAPP 00270 *<cr><lf>MOTDETAT 000000 B<cr><etx><stx><lf>");
        const std::map<std::string, std::string> expectedMap = {
            {"ADCO", "031428097115"},
            {"OPTARIF", "BASE"},
            {"ISOUSC", "30"},
            {"BASE", "008718847"},
            {"PTEC", "TH.."},
            {"IINST", "001"},
            {"IMAX", "025"},
            {"PAPP", "00270"},
            {"MOTDETAT", "000000"}
        };

        shared::event::CEventHandler evtHandler;
        CTeleInfoReceiveBufferHandler bufferHandler(evtHandler,
                                                    shared::event::kUserFirstId,
                                                    boost::make_shared<BufferLoggerMock>(),
                                                    false);

        bufferHandler.activate();
        // First frame
        bufferHandler.push(shared::communication::CByteBuffer(
            serialTeleInfoMessage::normalizeFrame("<etx><stx><lf>ADCO 031428097115 @<cr><lf>OPTARIF BASE 0<cr><lf>ISOUSC 30 9<cr><lf>BAS")));

        //push after all last characters individually
        for (unsigned char counter : frame)
        {
            std::vector<unsigned char> vect;
            vect.push_back(counter);
            bufferHandler.push(shared::communication::CByteBuffer(vect));
        }
        BOOST_CHECK_EQUAL(evtHandler.waitForEvents(boost::date_time::min_date_time), shared::event::kUserFirstId);
        const auto out = evtHandler.getEventData<boost::shared_ptr<std::map<std::string, std::string>>>();
        BOOST_CHECK_EQUAL(*out == expectedMap, true);
    }

BOOST_AUTO_TEST_SUITE_END()
