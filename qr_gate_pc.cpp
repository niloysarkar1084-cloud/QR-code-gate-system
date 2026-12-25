#include <opencv2/opencv.hpp>
#include <zbar.h>
#include <iostream>
#include <set>
#include <string>

const std::set<std::string> APPROVED = {"STU-1001", "STU-1002", "STU-2001"};

const int SHOW_FRAMES = 45;

std::string readQr(const cv::Mat& frame, zbar::ImageScanner& scanner) {
    cv::Mat gray;
    cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);

    zbar::Image image(gray.cols, gray.rows, "Y800", gray.data,
                      gray.cols * gray.rows);

    if (scanner.scan(image) <= 0) {
        return "";
    }
    return image.symbol_begin()->get_data();
}

std::string getStudentId(const std::string& text) {
    std::string id = text;

    std::size_t pos = id.find("id=");
    if (pos != std::string::npos) {
        id = id.substr(pos + 3);
    }

    std::size_t end = id.find_first_of("& \r\n");
    if (end != std::string::npos) {
        id = id.substr(0, end);
    }

    return id;
}

void drawResult(cv::Mat& frame, bool allowed, const std::string& id) {
    cv::Scalar green(0, 150, 0);
    cv::Scalar red(0, 0, 200);
    cv::Scalar white(255, 255, 255);

    cv::rectangle(frame, cv::Rect(0, 0, frame.cols, 120),
                  allowed ? green : red, cv::FILLED);

    cv::putText(frame, allowed ? "ACCEPTED" : "DENIED", cv::Point(20, 65),
                cv::FONT_HERSHEY_SIMPLEX, 2, white, 4);

    cv::putText(frame, "ID: " + id, cv::Point(20, 105),
                cv::FONT_HERSHEY_SIMPLEX, 0.8, white, 2);
}

int main() {
    cv::VideoCapture camera(0);
    if (!camera.isOpened()) {
        std::cout << "Webcam not found" << std::endl;
        return 1;
    }

    zbar::ImageScanner scanner;
    scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 0);
    scanner.set_config(zbar::ZBAR_QRCODE, zbar::ZBAR_CFG_ENABLE, 1);

    std::cout << "Ready. Show a QR code. Press q or Esc to quit." << std::endl;

    std::string currentId;
    bool allowed = false;
    int framesLeft = 0;

    while (true) {
        cv::Mat frame;
        if (!camera.read(frame)) {
            break;
        }

        std::string text = readQr(frame, scanner);

        if (!text.empty()) {
            std::string id = getStudentId(text);
            bool isNewScan = (framesLeft == 0 || id != currentId);

            currentId = id;
            allowed = APPROVED.count(id) > 0;
            framesLeft = SHOW_FRAMES;

            // Print only once, not on every frame
            if (isNewScan) {
                std::cout << (allowed ? "ACCEPTED: " : "DENIED: ") << id
                          << std::endl;
            }
        }

        if (framesLeft > 0) {
            drawResult(frame, allowed, currentId);
            framesLeft--;
        }

        cv::imshow("QR Gate System", frame);

        int key = cv::waitKey(30) & 0xFF;
        if (key == 'q' || key == 27) {  // 27 is the Esc key
            break;
        }
    }

    return 0;
}