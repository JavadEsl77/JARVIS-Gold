#include "pch.h"
#include "MainPage.h"

namespace winrt::JarvisIslandPrototype::implementation
{
    MainPage::MainPage()
    {
        InitializeComponent();
    }

    void MainPage::OnRefreshClicked(IInspectable const&,
                                    Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        StatusText().Text(L"کنترل WinUI 3 پاسخ داد");
    }
}
