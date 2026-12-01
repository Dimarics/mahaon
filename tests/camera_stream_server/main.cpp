#include "mahaon/videocapture.h"
#include "mahaon/webserver.h"
#include <boost/asio/io_context.hpp>
#include <iostream>
#include <opencv2/highgui.hpp>

int main() {
    boost::asio::io_context ctx;
    WebServer server(ctx, 8081);
    VideoCapture videoCapture(ctx);
    videoCapture.onFrameReceived([&server](auto frame) {
        // cv::imshow("camera", *frame);
        // cv::waitKey(1);
        std::vector<uint8_t> buffer;
        cv::imencode(".jpg", *frame, buffer, {cv::IMWRITE_JPEG_QUALITY, 80});
        server.sendCameraFrame(buffer);
    });
    ctx.run();
    return 0;
}
