#pragma once

#include <vector>

namespace mcv
{
    class Mat;

    class BaseImageDecoder
    {
    public:
        BaseImageDecoder() = default;
        virtual ~BaseImageDecoder() = default;

        BaseImageDecoder(const BaseImageDecoder&) = delete;
        BaseImageDecoder& operator=(const BaseImageDecoder&) = delete;
        BaseImageDecoder(BaseImageDecoder&&) = default;
        BaseImageDecoder& operator=(BaseImageDecoder&&) = default;

        virtual bool readHeader() = 0;

        virtual bool readData(Mat& img) = 0;

        virtual void close()
        {
        }

        [[nodiscard]] int width() const noexcept
        {
            return m_width;
        }

        [[nodiscard]] int height() const noexcept
        {
            return m_height;
        }

    protected:
        int m_width{0};
        int m_height{0};
    };

    class BaseImageEncoder
    {
    public:
        BaseImageEncoder() = default;
        virtual ~BaseImageEncoder() = default;

        BaseImageEncoder(const BaseImageEncoder&) = delete;
        BaseImageEncoder& operator=(const BaseImageEncoder&) = delete;
        BaseImageEncoder(BaseImageEncoder&&) = default;
        BaseImageEncoder& operator=(BaseImageEncoder&&) = default;

        [[nodiscard]] virtual bool write(const Mat& img,
                                         const std::vector<int>& params) const = 0;
    };
} // namespace mcv
