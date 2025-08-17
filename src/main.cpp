#include "ib_client.h"
#include "order_manager.h"
#include "engine.h"
#include "imgui.h"
#include "implot.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include <GLFW/glfw3.h>
#include <chrono>
#include <thread>

int main() {
    // --- IB connect ---
    IbClient ib;
    if (!ib.connect("127.0.0.1", 7497, 42)) return 1;
    ib.reqAvailableFundsUSD();
    ib.subUnderlyingSPX();

    // --- Order manager with IB glue ---
    OrderManager om(
        /*place*/ [&](const OrderRequest& rq, double lmt){
            return ib.placeLimit(rq.conId, rq.action, rq.quantity, lmt, rq.ioc, rq.orderRef);
        },
        /*cancel*/ [&](int oid){ ib.cancelOrder(oid); }
    );
    Engine engine(ib, om);

    // --- GUI init ---
    glfwInit();
    GLFWwindow* win = glfwCreateWindow(1200, 800, "SPX Clicker", nullptr, nullptr);
    glfwMakeContextCurrent(win);
    glfwSwapInterval(1);
    IMGUI_CHECKVERSION(); ImGui::CreateContext(); ImPlot::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(win, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    float riskPct = 30.0f;

    while (!glfwWindowShouldClose(win)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // periodic engine work
        engine.refreshActiveExpiry();
        engine.updateSubscriptions();
        engine.onUiTick();     // drives mid->ask/bid escalations
        om.onUiTick();

        ImGui::Begin("SPX Clicker");
        ImGui::SetWindowSize(ImVec2(1180, 780), ImGuiCond_FirstUseEver);

        ImGui::InputFloat("Risk % of Available Funds", &riskPct, 1.0f, 5.0f, "%.1f");
        if (riskPct < 1.0f) riskPct = 1.0f; if (riskPct > 100.0f) riskPct = 100.0f;

        ImGui::Separator();
        if (ImGui::Button("Long Call", ImVec2(200, 50))) engine.longCall(riskPct);
        ImGui::SameLine();
        if (ImGui::Button("Long Put", ImVec2(200, 50))) engine.longPut(riskPct);
        ImGui::SameLine();
        if (ImGui::Button("Close All", ImVec2(200, 50))) engine.closeAll();
        ImGui::SameLine();
        if (ImGui::Button("Reverse Position", ImVec2(200, 50))) engine.reversePosition(riskPct);

        ImGui::Separator();
        // Positions (only side/strike/qty)
        std::vector<std::string> posRows;
        engine.getVisiblePositions(posRows);
        ImGui::Text("Open Positions:");
        for (auto& row : posRows) ImGui::BulletText("%s", row.c_str());

        ImGui::Separator();
        // Chart placeholder (your ImPlot candlestick + trade markers)
        if (ImPlot::BeginPlot("SPX - Today")) {
            // ImPlot::PlotLine(...) or candlesticks; and overlay markers ▲ ▼ at exec times
            ImPlot::EndPlot();
        }

        ImGui::End();

        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(win, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(win);

        // keep frame time reasonable
        std::this_thread::sleep_for(std::chrono::milliseconds(8));
    }

    ImGui_ImplOpenGL3_Shutdown(); ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext(); ImGui::DestroyContext();
    glfwDestroyWindow(win); glfwTerminate();

    ib.disconnect();
    return 0;
}
